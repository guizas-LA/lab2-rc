Reinicirar tudo incluindo o switch : /system reset-configuration

ether 1 e ether 2 (switch) : ligado ao tux103 E1 e tux104 E1
ether 3 e ether 4 _ tux102 E1 tux104 E2

# tux103
ifconfig if_e1 up
ifconfig if_e1 172.16.Y0.1/24

# tux104
ifconfig if_e1 up
ifconfig if_e1 172.16.Y0.254/24
ifconfig if_e2 172.16.Y1.253/24

# tux102
ifconfig if_e1 up
ifconfig if_e1 172.16.Y1.1/24


# bridges
/interface bridge add name=bridge100
/interface bridge add name=bridge101
/interface bridge port remove [find interface=ether1]
/interface bridge port remove [find interface=ether2]
/interface bridge port remove [find interface=ether3]
/interface bridge port remove [find interface=ether4]
/interface bridge port remove [find interface=ether5]
/interface bridge port add bridge=bridge100 interface=ether1
/interface bridge port add bridge=bridge100 interface=ether2
/interface bridge port add bridge=bridge101 interface=ether3
/interface bridge port add bridge=bridge101 interface=ether4
/interface bridge port add bridge=bridge101 interface=ether5
/interface bridge port print brief