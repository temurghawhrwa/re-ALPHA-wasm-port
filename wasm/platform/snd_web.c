/*
 * Sound backend for the Emscripten build. Replaces snd_win.c.
 *
 * Feeds the Quake/HL DMA ring buffer into a Web Audio ScriptProcessorNode.
 * Call SNDDMA_Resume() from a user-gesture handler (canvas click) so the
 * AudioContext can start under browser autoplay policy.
 */
#include <emscripten.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "quakedef.h"
#include "sound.h"

void *pDSBuf = NULL;
int gSndBufSize = 0;

static dma_t web_shm;
static int snd_inited;
static int sample_rate = 22050;
/* Ring size in mono samples (interleaved LRLR...). */
static int ring_samples = 32768;

/* -------------------------------------------------------------------------- */
/* JS side: AudioContext + ScriptProcessor pulling int16 stereo from HEAP     */
/* -------------------------------------------------------------------------- */

EM_JS(int, wa_audio_init, (int rate, int ring_mono_samples, int buf_ptr), {
  try {
    var Ctx = window.AudioContext || window.webkitAudioContext;
    if (!Ctx) return 0;

    var ctx = new Ctx({sampleRate: rate});
    var actualRate = ctx.sampleRate | 0;

    var frames = 2048;
    var node = ctx.createScriptProcessor(frames, 0, 2);

    Module._wa_ctx = ctx;
    Module._wa_node = node;
    Module._wa_buf_ptr = buf_ptr | 0;
    Module._wa_ring_mono = ring_mono_samples | 0;
    Module._wa_read_pos = 0;
    Module._wa_samplepos = 0;

    node.onaudioprocess = function (e) {
      var outL = e.outputBuffer.getChannelData(0);
      var outR = e.outputBuffer.getChannelData(1);
      var n = outL.length;

      /* Fresh Int16 view each callback — works with growable memory and
         Emscripten builds where Module.HEAP16 is undefined. */
      var mem = null;
      if (Module.wasmMemory && Module.wasmMemory.buffer)
        mem = Module.wasmMemory.buffer;
      else if (typeof wasmMemory !== 'undefined' && wasmMemory.buffer)
        mem = wasmMemory.buffer;
      else if (Module.HEAP16 && Module.HEAP16.buffer)
        mem = Module.HEAP16.buffer;
      else if (typeof HEAP16 !== 'undefined' && HEAP16.buffer)
        mem = HEAP16.buffer;
      if (!mem) return;

      var heap = new Int16Array(mem);
      var base = (Module._wa_buf_ptr >> 1);
      var ring = Module._wa_ring_mono | 0;
      var pos = Module._wa_read_pos | 0;
      var scale = 1.0 / 32768.0;
      var i, idx;
      var mask = ring - 1;
      if ((ring & mask) !== 0) mask = 0;

      for (i = 0; i < n; i++) {
        idx = base + (mask ? (pos & mask) : (pos % ring));
        outL[i] = heap[idx] * scale;
        pos++;
        idx = base + (mask ? (pos & mask) : (pos % ring));
        outR[i] = heap[idx] * scale;
        pos++;
      }
      Module._wa_read_pos = mask ? (pos & mask) : (pos % ring);
      Module._wa_samplepos = Module._wa_read_pos;
    };

    var gain = ctx.createGain();
    gain.gain.value = 1.0;
    node.connect(gain);
    gain.connect(ctx.destination);
    Module._wa_gain = gain;

    return actualRate > 0 ? actualRate : rate;
  } catch (err) {
    console.error('wa_audio_init failed', err);
    return 0;
  }
});

EM_JS(void, wa_audio_resume, (), {
  var ctx = Module._wa_ctx;
  if (ctx && ctx.state === 'suspended') {
    ctx.resume().then(function () {
      console.log('Web Audio resumed');
    }).catch(function (e) {
      console.error('Web Audio resume failed', e);
    });
  }
});

EM_JS(void, wa_audio_shutdown, (), {
  try {
    if (Module._wa_node) {
      Module._wa_node.disconnect();
      Module._wa_node.onaudioprocess = null;
    }
    if (Module._wa_gain) Module._wa_gain.disconnect();
    if (Module._wa_ctx) Module._wa_ctx.close();
  } catch (e) {}
  Module._wa_node = null;
  Module._wa_gain = null;
  Module._wa_ctx = null;
});

EM_JS(int, wa_audio_getpos, (), {
  return (Module._wa_samplepos | 0);
});

/* -------------------------------------------------------------------------- */
/* Engine DMA interface                                                       */
/* -------------------------------------------------------------------------- */

void S_BlockSound(void) {}
void S_UnblockSound(void) {}
void S_BeginPrecaching(void) {}
void S_EndPrecaching(void) {}
int FreeSound(void) { return 0; }

int SNDDMA_InitDirect(void) { return 0; }
int SNDDMA_InitWav(void) { return 0; }

int SNDDMA_Init(void)
{
	int rate;
	int bytes;
	unsigned char *buf;

	if (snd_inited)
		return 1;

	bytes = ring_samples * (int)sizeof(short);
	buf = (unsigned char *)malloc((size_t)bytes);
	if (!buf)
	{
		Con_Printf("SNDDMA_Init: malloc failed\n");
		return 0;
	}
	memset(buf, 0, (size_t)bytes);

	rate = wa_audio_init(sample_rate, ring_samples, (int)(uintptr_t)buf);
	if (rate <= 0)
	{
		Con_Printf("SNDDMA_Init: Web Audio init failed\n");
		free(buf);
		return 0;
	}

	sample_rate = rate;

	memset(&web_shm, 0, sizeof(web_shm));
	web_shm.splitbuffer = 0;
	web_shm.samplebits = 16;
	web_shm.speed = sample_rate;
	web_shm.channels = 2;
	web_shm.samples = ring_samples;
	web_shm.samplepos = 0;
	web_shm.soundalive = 1;
	web_shm.gamealive = 1;
	web_shm.submission_chunk = 1;
	web_shm.buffer = buf;

	shm = &web_shm;
	gSndBufSize = bytes;
	snd_inited = 1;

	Con_Printf("Web Audio DMA: %d Hz, %d mono samples (%.1f KB)\n",
		sample_rate, ring_samples, bytes / 1024.0f);
	return 1;
}

int SNDDMA_GetDMAPos(void)
{
	int pos;

	if (!snd_inited || !shm)
		return 0;

	pos = wa_audio_getpos();
	if (pos < 0)
		pos = 0;
	pos %= shm->samples;
	shm->samplepos = pos;
	return pos;
}

void SNDDMA_Submit(void)
{
	/* Pull model: ScriptProcessor drains the ring; nothing to push. */
}

void SNDDMA_Shutdown(void)
{
	if (!snd_inited)
		return;

	wa_audio_shutdown();
	if (web_shm.buffer)
	{
		free(web_shm.buffer);
		web_shm.buffer = NULL;
	}
	shm = NULL;
	snd_inited = 0;
	gSndBufSize = 0;
}

/* Call from a user-gesture path (canvas click / mouse activate). */
void SNDDMA_Resume(void)
{
	if (snd_inited)
		wa_audio_resume();
}