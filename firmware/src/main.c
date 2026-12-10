#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/int32.h>
#include <rmw_microros/rmw_microros.h>
#include <microros_transports.h>

#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static volatile int32_t cliques = 0;
static volatile bool estado_atualizado = false;

void subscription_callback(const void *msgin)
{
	const std_msgs__msg__Int32 *msg = (const std_msgs__msg__Int32 *)msgin;
	int32_t recebido = msg->data;

	if (recebido < 0) {
		recebido = 0;
	}

	cliques = recebido;
	estado_atualizado = true;
}

int main(void)
{
	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}

	/* Inicia com o LED desligado */
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

	/* Configura o transporte serial via cabo USB */
	rmw_uros_set_custom_transport(
		true,
		(void *) &default_params,
		zephyr_transport_open,
		zephyr_transport_close,
		zephyr_transport_write,
		zephyr_transport_read
	);

	rcl_allocator_t allocator = rcl_get_default_allocator();
	rclc_support_t support;
	rcl_node_t node;
	rcl_subscription_t subscriber;
	rclc_executor_t executor;
	std_msgs__msg__Int32 msg;

	/* Aguarda o microros-agent conectar no Ubuntu */
	while (rclc_support_init(&support, 0, NULL, &allocator) != RCL_RET_OK) {
		k_msleep(500);
	}

	rclc_node_init_default(&node, "pico_led_node", "", &support);

	rclc_subscription_init_default(
		&subscriber,
		&node,
		ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32),
		"led_clicks"
	);

	rclc_executor_init(&executor, &support.context, 1, &allocator);
	rclc_executor_add_subscription(
		&executor,
		&subscriber,
		&msg,
		&subscription_callback,
		ON_NEW_DATA
	);

	bool led_ligado = false;
	int64_t ultimo_toggle = k_uptime_get();

	while (1) {
		/* Checa mensagens do ROS 2 por até 10 ms sem travar o loop */
		rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));

		int32_t modo = cliques;

		if (estado_atualizado) {
			estado_atualizado = false;
			ultimo_toggle = k_uptime_get();

			if (modo == 0) {
				led_ligado = false;
				gpio_pin_set_dt(&led, 0);
			} else {
				/* 1º clique: acende fixo; 2º em diante: começa aceso imediatamente */
				led_ligado = true;
				gpio_pin_set_dt(&led, 1);
			}
		}

		if (modo >= 2) {
			/* 2º clique = 1000 ms (1x); 3º = 500 ms (2x); 4º = 333 ms (3x)... */
			int64_t intervalo_ms = 1000 / (modo - 1);
			if (intervalo_ms < 10) {
				intervalo_ms = 10;
			}

			int64_t agora = k_uptime_get();
			if ((agora - ultimo_toggle) >= intervalo_ms) {
				led_ligado = !led_ligado;
				gpio_pin_set_dt(&led, led_ligado ? 1 : 0);
				ultimo_toggle = agora;
			}
		}

		k_msleep(5);
	}

	return 0;
}

/* Funções auxiliares necessárias para linkagem do Micro-ROS no RP2040 */
int clock_gettime(clockid_t clk_id, struct timespec *tp)
{
	ARG_UNUSED(clk_id);

	if (tp == NULL) {
		return -1;
	}

	uint64_t ns = k_ticks_to_ns_floor64((uint64_t)k_uptime_ticks());
	tp->tv_sec = (time_t)(ns / 1000000000ULL);
	tp->tv_nsec = (long)(ns % 1000000000ULL);
	return 0;
}

bool __atomic_test_and_set(volatile void *ptr, int memorder)
{
	ARG_UNUSED(memorder);

	unsigned int key = irq_lock();
	volatile uint8_t *p = (volatile uint8_t *)ptr;
	bool old = (*p != 0);
	*p = 1;
	irq_unlock(key);

	return old;
}