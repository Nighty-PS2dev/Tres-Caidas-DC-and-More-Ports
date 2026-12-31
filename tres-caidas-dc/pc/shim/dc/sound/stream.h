#pragma once

typedef void *snd_stream_hnd_t;
typedef void *(*snd_stream_cb_t)(snd_stream_hnd_t hnd, int smp_req, int *smp_recv);

int snd_stream_init(void);
snd_stream_hnd_t snd_stream_alloc(snd_stream_cb_t cb, int bufsize);
int snd_stream_start(snd_stream_hnd_t hnd, int freq, int stereo);
int snd_stream_queue_go(snd_stream_hnd_t hnd);
void snd_stream_poll(snd_stream_hnd_t hnd);
void snd_stream_shutdown(void);
