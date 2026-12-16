#include "rgb.h"
#include "color_utilities.h"
#include "advanced_usb_control.h"
#include "settings.h"

#define NR_LEDS 10

uint8_t animation_running = 0;
uint16_t phases[NR_LEDS];
int frameno;
static int tween = -NR_LEDS;
static int tweendir = 0;

#if defined(HW_VERSION) && HW_VERSION==1
// Leds on first revision are VERY bright
#define MAX_BRIGHTNESS 65535/2
#else
#define MAX_BRIGHTNESS 255
#endif

uint16_t max_brightness = MAX_BRIGHTNESS;

static led_strip_handle_t leds;
static TimerHandle_t led_timer;

long map(long x, long in_min, long in_max, long out_min, long out_max)
{
	return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

uint32_t fire_ice(int ledno)
{
	uint8_t index = (phases[ledno])>>8;
	uint8_t rsbase = sintable[index];
	uint8_t rs = rsbase>>3;
	uint32_t ice = ((huetable[(rs+190)&0xff]>>1)<<16) | (huetable[(rs+30)&0xff]) | ((huetable[(rs+0)]>>1)<<8);
	uint32_t fire  = 0x7f0000 | ((rsbase>>1)<<8) | ((rsbase>>6));

	// Because this chip doesn't natively support multiplies, we are going to avoid tweening of 1..254.
	return TweenHexColors(ice, fire, (tween + ledno)); // Where "tween" is a value from 0 ... 255
	// return TweenHexColors( fire, ice, tween ); // Where "tween" is a value from 0 ... 255
}

void led_anim_callback(TimerHandle_t timer)
{
	(void)timer;
	frameno++;

	if (frameno == 1024) {
		tweendir = 1;
	}
	if (frameno == 2048) {
		tweendir = -1;
		frameno = 0;
	}

	if (tweendir) {
		int t = tween + tweendir;
		if( t > 255 ) t = 255;
		if( t < -NR_LEDS ) t = -NR_LEDS;
		tween = t;
	}

	for (int k = 0; k < NR_LEDS; k++) {
		phases[k] += ((((rands[k&0xff])+0xf)<<2) + (((rands[k&0xff])+0xf)<<1))>>1;
	}

	for (int i = 0; i < 3; i++) {
		uint32_t compound = fire_ice(i);
		uint16_t r = map((compound>>16)&0xff,0,255,0,max_brightness);
		uint16_t g = map((compound>>8)&0xff,0,255,0,max_brightness);
		uint16_t b = map(compound&0xff,0,255,0,max_brightness);
		led_strip_set_pixel(leds, i, r, g, b);
	}
	led_strip_refresh(leds);
	xTimerStart(led_timer, 0);
}

void led_anim_start()
{
	if(led_timer) xTimerStop(led_timer, 0);

	led_timer = xTimerCreate ("led_callback", pdMS_TO_TICKS (20), pdFALSE, NULL, led_anim_callback);
	assert(led_timer);
	xTimerStart(led_timer, 0);
	animation_running = 1;
}

void led_anim_stop()
{
	// DEBUG_PRINT("stop led_timer\n");
	xTimerStop(led_timer, 0);
	led_strip_set_pixel(leds, 0, 0, 0, 0);
	led_strip_set_pixel(leds, 1, 0, 0, 0);
	led_strip_set_pixel(leds, 2, 0, 0, 0);
	led_strip_refresh(leds);
	animation_running = 0;
}

void enable_animation(uint8_t enable)
{
	if (enable && !animation_running) led_anim_start(); 
	else if (!enable && animation_running) led_anim_stop();
}

void led_set_color(uint8_t led, uint32_t red, uint32_t green, uint32_t blue)
{
	if (!leds) return;
	led_anim_stop();
	led_strip_set_pixel(leds, led, red, green, blue);
	led_strip_refresh(leds);
}

void led_set_color8(uint8_t led, uint8_t red, uint8_t green, uint8_t blue)
{
	led_set_color(led, map(red, 0, 255, 0, max_brightness), map(green, 0, 255, 0, max_brightness), map(blue, 0, 255, 0, max_brightness));
}

void leds_set_color(uint32_t red, uint32_t green, uint32_t blue)
{
	if (!leds) return;
	led_anim_stop();
	led_strip_set_pixel(leds, 0, red, green, blue);
	led_strip_set_pixel(leds, 1, red, green, blue);
	led_strip_set_pixel(leds, 2, red, green, blue);
	led_strip_refresh(leds);
}

void leds_set_color8(uint8_t red, uint8_t green, uint8_t blue)
{
	leds_set_color(map(red, 0, 255, 0, max_brightness), map(green, 0, 255, 0, max_brightness), map(blue, 0, 255, 0, max_brightness));
}

void leds_reset_cb(TimerHandle_t timer)
{
	leds_set_color(0, 0, 0);
}

void leds_set_max_brightness(uint8_t brightness)
{
	if (!brightness) {
		max_brightness = MAX_BRIGHTNESS;
	}
	else {
		max_brightness = map(brightness, 0, 255, 0, MAX_BRIGHTNESS);
	}
}

void initLEDS(int pin, int n_leds)
{
	const led_strip_config_t leds_config = {
		.strip_gpio_num = pin,
		.max_leds = 10,
		.led_model = RGB_LED_TYPE,
		.color_component_format = RGB_LED_FORMAT,
		.flags.invert_out = false
	};
#if defined(RGB_USE_RMT) && RGB_USE_RMT
	const led_strip_rmt_config_t rmt_config = {
		.clk_src = RMT_CLK_SRC_DEFAULT,
		.resolution_hz = 10 * 1000 * 1000,
		.mem_block_symbols = 0,
		.flags.with_dma = false
	};
	ESP_ERROR_CHECK(led_strip_new_rmt_device(&leds_config, &rmt_config, &leds));
#elif defined(RGB_USE_SPI) && RGB_USE_SPI
	led_strip_spi_config_t spi_config = {
		.clk_src = SPI_CLK_SRC_DEFAULT, // different clock source can lead to different power consumption
		.spi_bus = SPI2_HOST,           // SPI bus ID
		.flags.with_dma = true, // Using DMA can improve performance and help drive more LEDs
	};
	ESP_ERROR_CHECK(led_strip_new_spi_device(&leds_config, &spi_config, &leds));
#endif
	if (GET_ANIMATION_SETTING) led_anim_start();
}
