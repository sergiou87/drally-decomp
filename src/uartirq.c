#include <conio.h>
#include <i86.h>

#include "network.h"

void __interrupt uart_interrupt_handler(void)
{
    int finished = 0;
    int count, value;
    unsigned short position;

    while (!finished) {
        switch (inp(uart_port_base + UART_IIR) & 7) {
        case UART_IIR_MODEM_STATUS:
            uart_modem_status = inp(uart_port_base + UART_MSR);
            break;
        case UART_IIR_LINE_STATUS:
            uart_line_status = inp(uart_port_base + UART_LSR);
            break;
        case UART_IIR_TX_EMPTY:
            count = uart_transmit_fifo_size;
            while ((position = network_drain_ring->read_index) != network_drain_ring->write_index) {
                if (count-- == 0)
                    break;
                value = network_drain_ring->data[position & 4095];
                outp(uart_port_base, value);
                ++network_drain_ring->read_index;
            }
            break;
        case UART_IIR_RX_DATA:
            do {
                value = inp(uart_port_base);
                position = network_control_ring->write_index;
                network_control_ring->data[position & 4095] = value;
                ++network_control_ring->write_index;
            } while (inp(uart_port_base + UART_LSR) & 1);
            break;
        default:
            finished = 1;
            break;
        }
    }
    outp(PIC_COMMAND_PORT, PIC_EOI);
}
