#!/usr/bin/env python3
import select
import sys
import termios
import tty

import rclpy
from rclpy.node import Node
from std_msgs.msg import Int32


class TecladoLedNode(Node):
    def __init__(self):
        super().__init__('teclado_led_node')
        self.publisher_ = self.create_publisher(Int32, 'led_clicks', 10)
        self.cliques = 0

    def publicar(self):
        msg = Int32()
        msg.data = self.cliques
        self.publisher_.publish(msg)

        if self.cliques == 0:
            estado = 'DESLIGADO'
        elif self.cliques == 1:
            estado = 'ACESO FIXO'
        else:
            fator = self.cliques - 1
            intervalo = max(10, 1000 // fator)
            estado = f'PISCANDO {fator}x (troca a cada {intervalo} ms)'

        print(f'Cliques: {self.cliques} -> LED {estado}')


def main():
    rclpy.init()
    node = TecladoLedNode()

    print('Aguardando conexão com o Raspberry Pi Pico via microros-agent...')
    try:
        while rclpy.ok() and node.publisher_.get_subscription_count() == 0:
            rclpy.spin_once(node, timeout_sec=0.1)
    except KeyboardInterrupt:
        node.destroy_node()
        rclpy.shutdown()
        print('\nCancelado.')
        return

    print('Pico conectado!\n')
    print('=== Controle do LED do Raspberry Pi Pico ===')
    print('  [J]          -> Próximo clique (liga / acelera)')
    print('  [K]          -> Volta um nível (desacelera)')
    print('  [R ou 0]     -> Desliga o LED (zera cliques)')
    print('  [Q ou Ctrl+C]-> Sair\n')

    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)

    try:
        tty.setcbreak(fd)
        while rclpy.ok():
            rclpy.spin_once(node, timeout_sec=0.0)
            pronto, _, _ = select.select([sys.stdin], [], [], 0.05)
            if not pronto:
                continue

            ch = sys.stdin.read(1).lower()

            if ch == 'j':
                node.cliques += 1
                node.publicar()
            elif ch == 'k':
                if node.cliques > 0:
                    node.cliques -= 1
                    node.publicar()
            elif ch in ('r', '0'):
                node.cliques = 0
                node.publicar()
            elif ch == 'q':
                break
    except KeyboardInterrupt:
        pass
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
        node.destroy_node()
        rclpy.shutdown()
        print('\nEncerrado.')


if __name__ == '__main__':
    main()
