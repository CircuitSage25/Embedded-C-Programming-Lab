// Exercise the real firmware ELF and observe simulated package pins.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/sim_vcd_file.h>

static avr_t *mcu;
static avr_irq_t *button;
static unsigned edges[8], level[8];
static uint64_t stamp[8][100];

static void check(int ok, const char *reason)
{
    if (!ok) {
        fprintf(stderr, "FAIL %s at %lu cycles\n", reason,
                (unsigned long)(mcu ? mcu->cycle : 0));
        exit(1);
    }
}

static void pin_changed(struct avr_irq_t *irq, uint32_t value, void *param)
{
    (void)irq;
    unsigned pin = *(unsigned *)param;
    value &= 1;
    if (value != level[pin]) {
        check(edges[pin] < 100, "unexpected edge storm");
        stamp[pin][edges[pin]++] = mcu->cycle;
        level[pin] = value;
    }
}

static void advance(unsigned us)
{
    while (mcu->cycle < 16ULL * us) {
        int state = avr_run(mcu);
        check(state != cpu_Done && state != cpu_Crashed, "MCU stopped");
    }
}

int main(int argc, char **argv)
{
    elf_firmware_t fw = {0};
    avr_vcd_t vcd;
    check(argc == 2 && elf_read_firmware(argv[1], &fw) == 0, "load ELF");
    mcu = avr_make_mcu_by_name("atmega328p");
    check(mcu && avr_init(mcu) == 0, "initialize AVR");
    mcu->frequency = 16000000;
    avr_load_firmware(mcu, &fw);
    check(avr_vcd_init(mcu, "build/trace.vcd", &vcd, 100) == 0, "init VCD");
    button = avr_io_getirq(mcu, AVR_IOCTL_IOPORT_GETIRQ('D'), 2);
    check(button && avr_vcd_add_signal(&vcd, button, 1, "PD2_button_n") == 0, "PD2");
    unsigned pins[] = {0, 1, 2, 5};
    const char *names[] = {"PB0_edge_irq", "PB1_timer_irq", "PB2_heartbeat", "PB5_led"};
    for (int i = 0; i < 4; i++) {
        avr_irq_t *sig = avr_io_getirq(mcu, AVR_IOCTL_IOPORT_GETIRQ('B'), pins[i]);
        check(sig && avr_vcd_add_signal(&vcd, sig, 1, names[i]) == 0, "PORTB");
        avr_irq_register_notify(sig, pin_changed, &pins[i]);
    }
    check(avr_vcd_start(&vcd) == 0, "start VCD");
    avr_raise_irq(button, 1);
    advance(1500);
    avr_ioport_state_t b = {0}, d = {0};
    avr_ioctl(mcu, AVR_IOCTL_IOPORT_GETSTATE('B'), &b);
    avr_ioctl(mcu, AVR_IOCTL_IOPORT_GETSTATE('D'), &d);
    check(b.ddr == 0x27 && !(d.ddr & 4) && (d.port & 4), "direction or pull-up");

    // One short tap, a bouncing press, a false release, then a clean press.
    static const unsigned times[] = {2200, 3700, 6200, 6700, 7200, 14200,
                                     15600, 21200, 28200, 36200};
    for (unsigned i = 0; i < sizeof(times)/sizeof(times[0]); i++) {
        advance(times[i]);
        avr_raise_irq(button, i & 1);
    }
    advance(44500);
    avr_vcd_stop(&vcd);
    avr_vcd_close(&vcd);
    printf("IRQ edges %u, timer ticks %u, heartbeat edges %u, LED transitions %u\n",
           edges[0], edges[1], edges[2], edges[5]);
    check(edges[0] == 10, "INT0 change count");
    check(edges[1] == 44 && edges[2] == 4, "timer or heartbeat");
    for (unsigned i = 1; i < edges[1]; i++) {
        uint64_t dt = stamp[1][i] - stamp[1][i-1];
        check(dt >= 15968 && dt <= 16032, "1 ms tick spacing");
    }
    for (unsigned i = 0; i < edges[2]; i++)
        check(stamp[2][i] - stamp[1][10*i+9] < 64, "heartbeat phase");
    check(edges[5] == 2 && !level[5], "extra press or wrong final LED");
    check(stamp[5][0] - stamp[1][11] < 128, "press must qualify at tick 12");
    check(stamp[5][1] - stamp[1][32] < 128, "press must qualify at tick 33");
    puts("PASS 16 MHz ATmega328P, GPIO, 1 ms timer and external interrupt");
    puts("PASS short tap rejected, LED toggled at ticks 12 and 33, final LED low");
    avr_terminate(mcu);
    return 0;
}
