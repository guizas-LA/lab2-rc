## Exp. 1:

Reinicirar tudo incluindo o switch : /system reset-configuration


1. Ligar E1 de tux103 e E1 de tux104 ao switch


2. Configurar a interface if_e1 do tuxY3 e do tuxY4 com ifconfig:
    Nos dois : 
        sudo ifconfig if_e1 up
        sudo ifconfig if_e1 172.16.10(0 ou 1).(1 ou 254)/24

    
3. Anotar os endereços IP e MAC das interfaces de rede :
    No tux103 :
        IP: 172.16.100.1
        MAC: ether ec:75:0c:c2:3c:f5

    No tux104 : 
        IP: 172.16.100.254
        MAC: ether ec:75:0c:c2:51:4d


4. Usar o comando ping para verificar a conectividade entre os computadores
    Nos dois : 
        ping 172.16.100.(1 ou 254)
        Funcionou
    

5. Consultar as tabelas de encaminhamento (route -n) e ARP (arp -a) 
    Nos dois :
        sudo route -n
        sudo arp -a


6. Eliminar as entradas da tabela ARP em tuxY3 (arp -d ipaddress)
    No tux103 :
        sudo arp -d 172.16.100.254


7. Iniciar o Wireshark na interface tuxY3.if_e1 e começar a captura de pacotes
8. No tuxY3, executar ping para tuxY4 durante alguns segundos
    ping 172.16.100.254
9. Parar a captura de pacotes
10. Guardar o registo e analisá-lo em casa


### Questões:
» O que são os pacotes ARP e para que servem?
» Quais são os endereços MAC e IP dos pacotes ARP e porquê?
» Que pacotes são gerados pelo comando ping?
» Quais são os endereços MAC e IP dos pacotes de ping?
» Como determinar se uma trama Ethernet recebida é ARP, IP ou ICMP?
» Como determinar o comprimento de uma trama recebida?
» O que é a interface de loopback e qual é a sua importância?
