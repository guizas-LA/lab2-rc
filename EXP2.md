## Exp. 2:

Reinicirar tudo incluindo o switch : /system reset-configuration


1. Ligar e configurar a E1 do tuxY2 e anotar os seus endereços IP e MAC
    sudo ifconfig if_e1 up
    sudo ifconfig if_e1 172.16.101.1/24
    IP = 172.16.101.1
    MAC = ec:75:0c:c2:17:8b


2. Criar duas bridges no switch: bridgeY0 e bridgeY1
    /interface bridge add name=bridge10(0 e 1)
    /interface bridge print


3.Retirar da bridge predefinida (bridge) as portas ligadas ao tuxY3, tuxY4 e tuxY2 e
adicioná-las às bridges bridgeY0 e bridgeY1 correspondentes
    /interface bridge port remove [find interface =ether(3 e 4 e 2)]
    /interface bridge port print
    /interface bridge port print

    /interface bridge port add bridge=bridge100 interface=ether(3 e 4)
    /interface bridge port add bridge=bridge101 interface=ether2
    /interface bridge port print


4. Iniciar a captura na interface tuxY3.if_e1
5. No tuxY3, executar ping para o tuxY4 e depois para o tuxY2
    ping


7. Iniciar novas capturas nas interfaces tuxY2.if_e1, tuxY3.if_e1 e tuxY4.if_e1
8. No tuxY3, executar ping em broadcast (ping -b 172.16.Y0.255) durante alguns
segundos


### Questões:
» Como configurar bridgeY0?
» Quantos domínios de broadcast existem? Como se pode concluir isso a partir dos
registos?