#include <stdint.h>
#include <string.h>

static int semihost_call(int service, void *opaque)
{
	// 強迫編譯器把變數 r0 放在 CPU 的 R0 暫存器裡，並且初始值是 service。
	register int r0 asm("r0") = service;
	// 同樣，把 arg 這個指標放進 R1。
	register void *r1 asm("r1") = opaque;
	register int result asm("r0");
	asm volatile("bkpt 0xab"
	             : "=r" (result) : "r" (r0), "r" (r1));
	return result;
}

enum SEMIHOST_SVC {
	SYS_WRITE = 0x05,
};

void sh_puts(const char *s)
{
    uint32_t param[] = {
        1,
        (uint32_t)s,
        strlen(s)
    };
    semihost_call(SYS_WRITE, param);
}

void main(void)
{
	char message[] = "Hello World!\n";
	// R1 指向一個參數表（argument block）
	uint32_t param[] = { 1, (uint32_t) message, sizeof(message) };
	semihost_call(SYS_WRITE, (void *) param);

	char message2[] = "sh_puts : Hello!\n";
	sh_puts(message2);
	while (1);
}
