/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Button interrupt and semaphore on a Raspberry Pi Pico. The interrupt
 * handler only gives a semaphore. A thread waits for it, filters out
 * contact bounce and toggles the LED.
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/printk.h>

#define DEBOUNCE_MS     30
#define STACK_SIZE      1024
#define BUTTON_PRIORITY 5

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);

/* Starts empty and holds one signal at most. */
K_SEM_DEFINE(button_sem, 0, 1);

/* Raw interrupt count, bounces included. */
static atomic_t irq_count = ATOMIC_INIT(0);

static struct gpio_callback button_cb;

/* Runs in interrupt context, so keep it short and never sleep here. */
static void button_isr(const struct device *port, struct gpio_callback *cb,
		       gpio_port_pins_t pins)
{
	atomic_inc(&irq_count);
	k_sem_give(&button_sem);
}

static void button_thread(void *p1, void *p2, void *p3)
{
	uint32_t presses = 0;

	while (1) {
		/* Sleep until the interrupt handler gives the semaphore. */
		k_sem_take(&button_sem, K_FOREVER);

		/* Let the contacts settle and discard signals from bounces. */
		k_msleep(DEBOUNCE_MS);
		k_sem_reset(&button_sem);

		/* Ignore bounces that come from releasing the button. */
		if (gpio_pin_get_dt(&button) != 1) {
			continue;
		}

		presses++;
		gpio_pin_toggle_dt(&led);
		printk("[button] press #%u, interrupts: %ld\n", presses,
		       (long)atomic_get(&irq_count));
	}
}

K_THREAD_DEFINE(button_tid, STACK_SIZE, button_thread, NULL, NULL, NULL,
		BUTTON_PRIORITY, 0, 0);

int main(void)
{
	if (!gpio_is_ready_dt(&led) || !gpio_is_ready_dt(&button)) {
		printk("GPIO not ready\n");
		return 0;
	}

	if (gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE) < 0 ||
	    gpio_pin_configure_dt(&button, GPIO_INPUT) < 0) {
		printk("GPIO setup failed\n");
		return 0;
	}

	gpio_init_callback(&button_cb, button_isr, BIT(button.pin));

	if (gpio_add_callback_dt(&button, &button_cb) < 0 ||
	    gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE) < 0) {
		printk("Button interrupt setup failed\n");
	}

	return 0;
}
