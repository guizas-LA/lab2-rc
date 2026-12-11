## Exp. 4:

1. Ligar ether1 do RC à rede do laboratório em PY.24 (com NAT ativo por
predefinição) e a ether2 do RC a uma porta da bridgeY1. Configurar os
endereços IP de RC através da consola série do router

/ip address add address=172.16.1.109/24 interface=ether1
/ip address add address=172.16.101.254/24 interface=ether2
/ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
/ip route add dst-address=172.16.100.0/24 gateway=172.16.101.253
/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1


2. Verificar as rotas e adicionar, se necessário:
— no tuxY3, rotas para 172.16.Y1.0/24 e 172.16.1.0/24
— no tuxY4, uma rota para 172.16.1.0/24
— no tuxY2, rotas para 172.16.Y0.0/24 e 172.16.1.0/24
— no RC, adicionar uma rota para 172.16.Y0.0/24


3. Com os comandos ping e o Wireshark, verificar se o tuxY3 consegue alcançar
todas as interfaces de rede do tuxY2, tuxY4 e RC


4. No tuxY2
— Executar o seguinte:
⬥ sysctl net.ipv4.conf.if_e1.accept_redirects=0
⬥ sysctl net.ipv4.conf.all.accept_redirects=0
— No tuxY2, alterar as rotas para usar o RC como gateway para a sub-rede 172.16.Y0.0/24, em
vez do tuxY4
— No tuxY2, executar ping para o tuxY3
— Usando a captura no tuxY2, analisar o percurso dos pacotes ICMP ECHO e ECHO-REPLY
(observar os endereços MAC)
— No tuxY2, executar traceroute tuxY3
— No tuxY2, alterar as rotas para voltar a usar o tuxY4 como gateway para 172.16.Y0.0/24, em
vez do RC. Executar traceroute tuxY3
— Ativar a aceitação de ICMP redirect no tuxY2 quando não existir rota para 172.16.Y0.0/24 via
tuxY4 e analisar o que acontece