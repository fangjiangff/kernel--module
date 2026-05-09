obj-m += prefetcher_sysfs.o

all: module app

module:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

app:
	gcc app.c -o app

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
	rm -f app