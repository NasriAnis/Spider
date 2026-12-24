#ifndef PIC_H
#define PIC_H

#include <int.h>

void pic_init(void);
void pic_disable(void);
void pic_setup_icw(void);
void pic_set_masks(uint8_t master_mask, uint8_t slave_mask);
void pic_send_eoi(uint8_t irq);
void pic_unmask_irq(uint8_t irq);

#endif /* PIC_H */
