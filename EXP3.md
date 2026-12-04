## Exp. 3:


1. Transformar o tuxY4 (Linux) num router
– Configurar também a interface if_e2 de tuxY4 e adicioná-la à bridgeY1 na E2
    sudo ipconfig if_e2 up
    sudo ifconfig if_e2 172.16.101.253/24
    Adicionar o E2 do tux104 à bridge101 (no switch)

– Ativar o encaminhamento IP
    sudo sysctl net.ipv4.ip_forward=1

– Desativar ICMP echo-ignore-broadcast

– Configurar iptables
    sudo iptables -P FORWARD ACCEPT
    sudo iptables -F FORWARD


2. Observar os endereços MAC e IP na interface tuxY4.if_e1 e tuxY4.if_e2
    ifconfig if_e1       MAC = ec:75:0c:c2:51:4d IP = 172.16.100.254
    ifconfig if_e2       MAC = ec:75:0c:c2:17:2a IP = 172.16.101.253

3. Reconfigurar o tuxY3 e tuxY2 para que comuniquem entre si
    No tux103
        route add -net 172.16.101.0/24 gw 172.16.100.254
                        (para onde)         (por onde)
    No tux102
        route add -net 172.16.100.0/24 gw 172.16.101.253

4. Observar as rotas disponíveis nos 3 tux (route -n)
    route -n

5. Iniciar a captura no tuxY3
    
6. A partir do tuxY3, executar ping para as outras interfaces de rede
(172.16.Y0.254, 172.16.Y1.253, 172.16.Y1.1) e verificar a conectividade
    ping 172.16.100.254
    ping 172.16.101.253
    ping 172.16.101.1

7. Parar a captura e guardar os registos


8. Iniciar a captura no tuxY4, usando 2 instâncias do Wireshark, uma por interface
de rede


9. Limpar as tabelas ARP nos 3 tux
    tux103: arp -d 172.16.100.254
    tux104: arp -d 172.16.100.1 e arp -d 172.16.101.1
    tux102: arp -d 172.16.101.253

10. No tuxY3, executar ping para o tuxY2 durante alguns segundos.
    ping 172.16.101.1

11. Parar as capturas no tuxY4 e guardar os registos


### Questões

Que rotas existem nos tux? Qual é o seu significado?
Que informação contém uma entrada da tabela de encaminhamento?
Que mensagens ARP e respetivos endereços MAC se observam e porquê?
Que pacotes ICMP se observam e porquê?
Quais são os endereços IP e MAC associados aos pacotes ICMP e porquê?