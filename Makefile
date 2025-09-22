obj-m += calculator.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

install: all
	sudo insmod calculator.ko

uninstall:
	sudo rmmod arithmetic_driver

test: all install
	@echo "Driver installed. Check dmesg for major number."
	@echo "Then run: sudo mknod /dev/calculator c [MAJOR_NUMBER] 0"
	@echo "And test with: echo '5+3' > /dev/calculator && cat /dev/calculator"

.PHONY: all clean install uninstall test
