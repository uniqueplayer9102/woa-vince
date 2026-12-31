// SPDX-License-Identifier: GPL-2.0+
/* Offline only. Simulated AP-owned fields and a synthetic peer.
 * No MMIO, queue data, interrupt callbacks or power messages. */
enum phase34 { IDLE, WAIT_OPEN, OPEN, WAIT_CLOSE, CLOSED, UNCERTAIN };
struct link {
    unsigned epoch, tx, rx, tx_flags, rx_flags, tx_head, rx_tail;
    unsigned signals, started;
    enum phase34 phase;
};
static void announce(struct link *l, unsigned state, enum phase34 phase, unsigned now)
{
    l->tx=state;
    l->tx_flags=0x40 | (state==2 ? 7 : 0);
    l->signals++;
    l->phase=phase;
    l->started=now;
}
/* Caller models exclusive ownership and empty, stable queues separately.
 * Only BLOCKREADINTR may be set. More conservative than the vendor retry. */
static int begin(struct link *l, unsigned owner)
{
    if (!owner || l->epoch!=owner || l->phase!=IDLE || l->tx || l->rx!=4 ||
        ((l->tx_flags|l->rx_flags)&~0x80u)) return 0;
    l->tx_head=l->rx_tail=0;
    announce(l,1,WAIT_OPEN,0);
    return 1;
}
static void observe(struct link *l, unsigned owner, unsigned remote,
                    int acknowledged, unsigned now)
{
    if (l->phase==UNCERTAIN || l->phase==CLOSED || l->phase==IDLE) return;
    if (owner!=l->epoch || now-l->started>=1000 || remote>4 || remote==3) {
        l->phase=UNCERTAIN;
        return;
    }
    l->rx=remote;
    if (acknowledged) l->tx_flags&=~0x40u;
    if (l->phase==WAIT_OPEN) {
        if (remote==2 && !(l->tx_flags&0x40)) announce(l,2,OPEN,now);
    } else if (l->phase==OPEN) {
        if (remote!=2) l->phase=UNCERTAIN;
        else if (!(l->tx_flags&0x40)) announce(l,0,WAIT_CLOSE,now);
    } else if ((remote==4 || remote==0) && !(l->tx_flags&0x40)) {
        l->phase=CLOSED;
    }
}
