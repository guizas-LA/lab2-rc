Reinicirar tudo incluindo o switch : /system reset-configuration

ether 1 e ether 2 (switch) : ligado ao tux103 E1 e tux104 E1
ether 3 e ether 4 _ tux102 E1 tux104 E2

# tux103
ifconfig if_e1 up
ifconfig if_e1 172.16.100.1/24

# tux104
ifconfig if_e1 up
ifconfig if_e1 172.16.100.254/24

# tux102
ifconfig if_e1 up
ifconfig if_e1 172.16.101.1/24