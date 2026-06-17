#include "realtime.h"

#include <windows.h>

#define INITGUID
#include <initguid.h>

#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>
#include <stdint.h>


#include "dsp.h"
#include "wav.h"

static int16_t read_pcm16_sample(const BYTE *data, UINT32 frame, UINT32 channel, UINT32 channels) {
    const UINT32 index = (frame * channels + channel) * 2;
    return (int16_t)(data[index] | ((int16_t)data[index + 1] << 8));
}

static float read_float_sample(const BYTE *data, UINT32 frame, UINT32 channel, UINT32 channels) {
    const UINT32 index = (frame * channels + channel) * 4;
    const float value = *(const float *)(data + index);
    return value;
}

static void write_pcm16_sample(BYTE *data, UINT32 frame, UINT32 channel, UINT32 channels, int16_t value) {
    const UINT32 index = (frame * channels + channel) * 2;
    data[index] = (BYTE)(value & 0xFF);
    data[index + 1] = (BYTE)((value >> 8) & 0xFF);
}

static void write_float_sample(BYTE *data, UINT32 frame, UINT32 channel, UINT32 channels, float value) {
    const UINT32 index = (frame * channels + channel) * 4;
    *(float *)(data + index) = value;
}

int realtime_run(const char *effect_name) {
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao inicializar COM: 0x%08lx\n", (unsigned long)hr);
        return 1;
    }

    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *capture_device = NULL;
    IMMDevice *render_device = NULL;
    IAudioClient *capture_client = NULL;
    IAudioClient *render_client = NULL;
    IAudioCaptureClient *capture_capture = NULL;
    IAudioRenderClient *render_render = NULL;
    WAVEFORMATEX *capture_format = NULL;
    HANDLE event_handle = NULL;

    hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&enumerator);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao criar enumerador de dispositivos: 0x%08lx\n", (unsigned long)hr);
        CoUninitialize();
        return 2;
    }

    

    hr = enumerator->lpVtbl->GetDefaultAudioEndpoint(enumerator, eCapture, eConsole, &capture_device);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao obter dispositivo de captura padrão: 0x%08lx\n", (unsigned long)hr);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 3;
    }

    hr = enumerator->lpVtbl->GetDefaultAudioEndpoint(enumerator, eRender, eConsole, &render_device);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao obter dispositivo de saída padrão: 0x%08lx\n", (unsigned long)hr);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 4;
    }

    hr = capture_device->lpVtbl->Activate(capture_device, &IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&capture_client);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao ativar cliente de captura: 0x%08lx\n", (unsigned long)hr);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 5;
    }

    hr = render_device->lpVtbl->Activate(render_device, &IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&render_client);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao ativar cliente de saída: 0x%08lx\n", (unsigned long)hr);
        capture_client->lpVtbl->Release(capture_client);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 6;
    }

    hr = capture_client->lpVtbl->GetMixFormat(capture_client, &capture_format);
    if (FAILED(hr) || capture_format == NULL) {
        fprintf(stderr, "Falha ao obter formato de captura: 0x%08lx\n", (unsigned long)hr);
        render_client->lpVtbl->Release(render_client);
        capture_client->lpVtbl->Release(capture_client);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 7;
    }

    hr = render_client->lpVtbl->Initialize(render_client, AUDCLNT_SHAREMODE_SHARED, 0, 5000000, 0, capture_format, NULL);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao inicializar cliente de saída: 0x%08lx\n", (unsigned long)hr);
        CoTaskMemFree(capture_format);
        render_client->lpVtbl->Release(render_client);
        capture_client->lpVtbl->Release(capture_client);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 8;
    }

    hr = capture_client->lpVtbl->Initialize(capture_client, AUDCLNT_SHAREMODE_SHARED, 0, 5000000, 0, capture_format, NULL);
    if (FAILED(hr)) {
        fprintf(stderr, "Falha ao inicializar cliente de captura: 0x%08lx\n", (unsigned long)hr);
        CoTaskMemFree(capture_format);
        render_client->lpVtbl->Release(render_client);
        capture_client->lpVtbl->Release(capture_client);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 9;
    }

    event_handle = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (!event_handle) {
        fprintf(stderr, "Falha ao criar evento de áudio.\n");
        CoTaskMemFree(capture_format);
        render_client->lpVtbl->Release(render_client);
        capture_client->lpVtbl->Release(capture_client);
        render_device->lpVtbl->Release(render_device);
        capture_device->lpVtbl->Release(capture_device);
        enumerator->lpVtbl->Release(enumerator);
        CoUninitialize();
        return 10;
    }

    capture_client->lpVtbl->SetEventHandle(capture_client, event_handle);
    render_client->lpVtbl->SetEventHandle(render_client, event_handle);

    capture_client->lpVtbl->GetService(capture_client, &IID_IAudioCaptureClient, (void **)&capture_capture);
    render_client->lpVtbl->GetService(render_client, &IID_IAudioRenderClient, (void **)&render_render);

    capture_client->lpVtbl->Start(capture_client);
    render_client->lpVtbl->Start(render_client);

    printf("Modo tempo real ativo. Efeito: %s\n", effect_name ? effect_name : "delay");
    printf("Pressione Ctrl+C no terminal para encerrar.\n");

    EffectType effect = dsp_effect_from_name(effect_name);
    EffectParams params;
    params.type = effect;
    params.threshold = 0.75f;
    params.drive = 2.0f;
    params.mix = 0.50f;
    params.delay_samples = (uint32_t)(capture_format->nSamplesPerSec * 0.75f);
    params.bits = 8;

    while (1) {
        DWORD wait = WaitForSingleObject(event_handle, 1000);
        if (wait != WAIT_OBJECT_0) {
            continue;
        }

        UINT32 packet_count = 0;
        capture_capture->lpVtbl->GetNextPacketSize(capture_capture, &packet_count);
        while (packet_count > 0) {
            BYTE *capture_data = NULL;
            UINT32 frames_available = 0;
            DWORD flags = 0;
            UINT64 device_position = 0;
            UINT64 qpc_position = 0;
            capture_capture->lpVtbl->GetBuffer(capture_capture, &capture_data, &frames_available, &flags, &device_position, &qpc_position);

            if (frames_available > 0) {
                int16_t *mono = (int16_t *)calloc(frames_available, sizeof(int16_t));
                int16_t *processed = (int16_t *)calloc(frames_available, sizeof(int16_t));
                if (mono && processed) {
                    for (UINT32 i = 0; i < frames_available; ++i) {
                        if (capture_format->wFormatTag == WAVE_FORMAT_PCM) {
                            if (capture_format->wBitsPerSample == 16) {
                                int16_t sample = 0;
                                UINT32 channels = capture_format->nChannels;
                                if (channels > 1) {
                                    sample = (int16_t)((read_pcm16_sample(capture_data, i, 0, channels) + read_pcm16_sample(capture_data, i, 1, channels)) / 2);
                                } else {
                                    sample = read_pcm16_sample(capture_data, i, 0, channels);
                                }
                                mono[i] = sample;
                            }
                        } else if (capture_format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
                            if (capture_format->wBitsPerSample == 32) {
                                float sample = 0.0f;
                                UINT32 channels = capture_format->nChannels;
                                if (channels > 1) {
                                    sample = (read_float_sample(capture_data, i, 0, channels) + read_float_sample(capture_data, i, 1, channels)) * 0.5f;
                                } else {
                                    sample = read_float_sample(capture_data, i, 0, channels);
                                }
                                mono[i] = (int16_t)(sample * 32767.0f);
                            }
                        }
                    }

                    WavAudio audio = { capture_format->nSamplesPerSec, frames_available, mono };
                    if (dsp_apply_effect(&audio, effect, &params) == 0) {
                        for (UINT32 i = 0; i < frames_available; ++i) {
                            processed[i] = audio.samples[i];
                        }
                    } else {
                        for (UINT32 i = 0; i < frames_available; ++i) {
                            processed[i] = mono[i];
                        }
                    }

                    BYTE *render_data = NULL;
                    render_render->lpVtbl->GetBuffer(render_render, frames_available, &render_data);
                    if (render_data) {
                        for (UINT32 i = 0; i < frames_available; ++i) {
                            if (capture_format->wFormatTag == WAVE_FORMAT_PCM && capture_format->wBitsPerSample == 16) {
                                for (UINT32 ch = 0; ch < capture_format->nChannels; ++ch) {
                                    write_pcm16_sample(render_data, i, ch, capture_format->nChannels, processed[i]);
                                }
                            } else if (capture_format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT && capture_format->wBitsPerSample == 32) {
                                for (UINT32 ch = 0; ch < capture_format->nChannels; ++ch) {
                                    write_float_sample(render_data, i, ch, capture_format->nChannels, processed[i] / 32767.0f);
                                }
                            }
                        }
                        render_render->lpVtbl->ReleaseBuffer(render_render, frames_available, 0);
                    }

                    free(mono);
                    free(processed);
                }
            }

            capture_capture->lpVtbl->ReleaseBuffer(capture_capture, frames_available);
            capture_capture->lpVtbl->GetNextPacketSize(capture_capture, &packet_count);
        }
    }

    capture_client->lpVtbl->Stop(capture_client);
    render_client->lpVtbl->Stop(render_client);
    CloseHandle(event_handle);
    CoTaskMemFree(capture_format);
    if (capture_capture) capture_capture->lpVtbl->Release(capture_capture);
    if (render_render) render_render->lpVtbl->Release(render_render);
    render_client->lpVtbl->Release(render_client);
    capture_client->lpVtbl->Release(capture_client);
    render_device->lpVtbl->Release(render_device);
    capture_device->lpVtbl->Release(capture_device);
    enumerator->lpVtbl->Release(enumerator);
    CoUninitialize();
    return 0;
}
