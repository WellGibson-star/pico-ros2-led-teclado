# Controle de LED no Raspberry Pi Pico via Teclado (ROS 2 + Micro-ROS + Zephyr)

Projeto de comunicação via USB CDC ACM entre um nó ROS 2 em Python no Ubuntu e um firmware em C rodando Zephyr RTOS + Micro-ROS no Raspberry Pi Pico (RP2040).

## Estrutura
- `firmware/`: Código em C (`main.c`), `CMakeLists.txt`, `prj.conf` e `app.overlay` do subscriber no tópico `/led_clicks` (`std_msgs/msg/Int32`).
- `ros2_node/teclado_led.py`: Nó ROS 2 que lê o teclado em tempo real e publica a contagem de cliques.
- `patches/`: Correções aplicadas ao `micro_ros_zephyr_module` para compatibilidade com Zephyr 4.5.99.

## Controles
- `J`: Próximo nível (1º clique liga fixo, 2º pisca a cada 1 s, 3º 2x mais rápido, 4º 3x...)
- `K`: Volta um nível
- `R` ou `0`: Desliga o LED
- `Q` ou `Ctrl+C`: Encerra o nó

## Execução
1. Terminal 1: `microros-agent` (reconecte o cabo USB do Pico após abrir o agente).
2. Terminal 2: `source /opt/ros/lyrical/setup.bash && python3 ros2_node/teclado_led.py`
