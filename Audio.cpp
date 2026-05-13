//==============================================================================
//
// Audio.cpp
//
//==============================================================================
#include "audio.h"
#include "time_manager.h"
#include <xaudio2.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <cassert>
#include <cstring>
#include <string>
#include <vector>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

//==============================================================================
// 内部構造体
//==============================================================================
struct AudioData {
    IXAudio2SourceVoice* sourceVoice = nullptr;
    BYTE* soundData = nullptr;
    WAVEFORMATEX waveFormat = {};
    int length = 0;
    int playLength = 0;
    bool isBGM = false;
    bool isLoaded = false;
};

//==============================================================================
// フェード状態
//==============================================================================
enum class FadeState {
    NONE,
    FADE_IN,
    FADE_OUT,
    CROSS_FADE
};

//==============================================================================
// 静的変数
//==============================================================================
static IXAudio2* g_xAudio = nullptr;
static IXAudio2MasteringVoice* g_masteringVoice = nullptr;
static AudioData g_audioData[static_cast<int>(AudioID::MAX)];
static bool g_mfInitialized = false;

// 音量
static float g_masterVolume = 1.0f;
static float g_bgmVolume = 1.0f;
static float g_seVolume = 1.0f;

// 個別音声のボリューム（0.0~1.0）
static float g_audioVolume[static_cast<int>(AudioID::MAX)];

// BGM状態
static AudioID g_currentBGM = AudioID::MAX;
static AudioID g_nextBGM = AudioID::MAX;
static float g_currentBGMVolume = 1.0f;
static float g_nextBGMVolume = 1.0f;
static bool g_bgmPaused = false;

// フェード状態
static FadeState g_fadeState = FadeState::NONE;
static float g_fadeTimer = 0.0f;
static float g_fadeDuration = 0.0f;

//==============================================================================
// 音声一覧（ID, パス, isBGM）
// ここに音声を追加してください。
//==============================================================================

struct AudioEntry {
    AudioID id;
    const char* path; 
    bool isBGM;
};

static const AudioEntry s_audioList[] = {
    // BGM
    { AudioID::BGM_TITLE, "resource/sound/BGM/game_title.wav", true },
	{ AudioID::BGM_RESULT, "resource/sound/BGM/game_result.wav", true },
    // SE
	{ AudioID::ENTER, "resource/sound/SE/game_enter.wav", false },
};

//==============================================================================
// 内部関数：拡張子判定
//==============================================================================
static bool HasExtension(const char* fileName, const char* ext) {
    std::string file(fileName);
    std::string extension(ext);
    if (file.length() < extension.length()) return false;
    return file.compare(file.length() - extension.length(), extension.length(), extension) == 0;
}

//==============================================================================
// 内部関数：WAVファイル読み込み
//==============================================================================
static bool LoadWavFile(const char* fileName, AudioData* outData) {
    if (fileName == nullptr) return false;

    HMMIO hmmio = mmioOpenA(const_cast<char*>(fileName), nullptr, MMIO_READ);
    if (!hmmio) return false;

    MMCKINFO riffChunk = {};
    riffChunk.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    if (mmioDescend(hmmio, &riffChunk, nullptr, MMIO_FINDRIFF) != MMSYSERR_NOERROR) {
        mmioClose(hmmio, 0);
        return false;
    }

    MMCKINFO fmtChunk = {};
    fmtChunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(hmmio, &fmtChunk, &riffChunk, MMIO_FINDCHUNK) != MMSYSERR_NOERROR) {
        mmioClose(hmmio, 0);
        return false;
    }

    WAVEFORMATEX wfx = {};
    if (fmtChunk.cksize >= sizeof(WAVEFORMATEX)) {
        mmioRead(hmmio, reinterpret_cast<HPSTR>(&wfx), sizeof(wfx));
    }
    else {
        PCMWAVEFORMAT pcmwf = {};
        mmioRead(hmmio, reinterpret_cast<HPSTR>(&pcmwf), sizeof(pcmwf));
        memcpy(&wfx, &pcmwf, sizeof(pcmwf));
        wfx.cbSize = 0;
    }
    mmioAscend(hmmio, &fmtChunk, 0);

    MMCKINFO dataChunk = {};
    dataChunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(hmmio, &dataChunk, &riffChunk, MMIO_FINDCHUNK) != MMSYSERR_NOERROR) {
        mmioClose(hmmio, 0);
        return false;
    }

    outData->soundData = new BYTE[dataChunk.cksize];
    LONG readLen = mmioRead(hmmio, reinterpret_cast<HPSTR>(outData->soundData), dataChunk.cksize);

    outData->length = readLen;
    outData->playLength = readLen / wfx.nBlockAlign;
    outData->waveFormat = wfx;

    mmioClose(hmmio, 0);

    HRESULT hr = g_xAudio->CreateSourceVoice(&outData->sourceVoice, &wfx);
    if (FAILED(hr)) {
        delete[] outData->soundData;
        outData->soundData = nullptr;
        return false;
    }

    outData->isLoaded = true;
    return true;
}

//==============================================================================
// 内部関数：MP3ファイル読み込み（Media Foundation）
//==============================================================================
static bool LoadMP3File(const char* fileName, AudioData* outData) {
    if (fileName == nullptr || !g_mfInitialized) return false;

    // char -> wchar_t 変換
    int wlen = MultiByteToWideChar(CP_UTF8, 0, fileName, -1, nullptr, 0);
    wchar_t* wFileName = new wchar_t[wlen];
    MultiByteToWideChar(CP_UTF8, 0, fileName, -1, wFileName, wlen);

    // SourceReader作成
    IMFSourceReader* reader = nullptr;
    HRESULT hr = MFCreateSourceReaderFromURL(wFileName, nullptr, &reader);
    delete[] wFileName;

    if (FAILED(hr)) return false;

    // PCM形式を要求
    IMFMediaType* mediaType = nullptr;
    hr = MFCreateMediaType(&mediaType);
    if (FAILED(hr)) {
        reader->Release();
        return false;
    }

    mediaType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    mediaType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);

    hr = reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, mediaType);
    mediaType->Release();

    if (FAILED(hr)) {
        reader->Release();
        return false;
    }

    // 変換後のフォーマット取得
    IMFMediaType* outputType = nullptr;
    hr = reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &outputType);
    if (FAILED(hr)) {
        reader->Release();
        return false;
    }

    WAVEFORMATEX* wfx = nullptr;
    UINT32 wfxSize = 0;
    hr = MFCreateWaveFormatExFromMFMediaType(outputType, &wfx, &wfxSize);
    outputType->Release();

    if (FAILED(hr)) {
        reader->Release();
        return false;
    }

    // 全サンプル読み込み
    std::vector<BYTE> audioBuffer;
    while (true) {
        IMFSample* sample = nullptr;
        DWORD flags = 0;

        hr = reader->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &sample);

        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
            if (sample) sample->Release();
            break;
        }

        if (sample) {
            IMFMediaBuffer* buffer = nullptr;
            hr = sample->ConvertToContiguousBuffer(&buffer);

            if (SUCCEEDED(hr)) {
                BYTE* data = nullptr;
                DWORD length = 0;
                hr = buffer->Lock(&data, nullptr, &length);

                if (SUCCEEDED(hr)) {
                    size_t oldSize = audioBuffer.size();
                    audioBuffer.resize(oldSize + length);
                    memcpy(audioBuffer.data() + oldSize, data, length);
                    buffer->Unlock();
                }
                buffer->Release();
            }
            sample->Release();
        }
    }

    reader->Release();

    if (audioBuffer.empty()) {
        CoTaskMemFree(wfx);
        return false;
    }

    // AudioData設定
    outData->soundData = new BYTE[audioBuffer.size()];
    memcpy(outData->soundData, audioBuffer.data(), audioBuffer.size());
    outData->length = static_cast<int>(audioBuffer.size());
    outData->playLength = outData->length / wfx->nBlockAlign;
    memcpy(&outData->waveFormat, wfx, sizeof(WAVEFORMATEX));

    CoTaskMemFree(wfx);

    // SourceVoice作成
    HRESULT hr2 = g_xAudio->CreateSourceVoice(&outData->sourceVoice, &outData->waveFormat);
    if (FAILED(hr2)) {
        delete[] outData->soundData;
        outData->soundData = nullptr;
        return false;
    }

    outData->isLoaded = true;
    return true;
}

//==============================================================================
// 内部関数：ファイル読み込み（自動判定）
//==============================================================================
static bool LoadAudioFile(const char* fileName, AudioData* outData) {
    if (fileName == nullptr) return false;

    if (HasExtension(fileName, ".mp3") || HasExtension(fileName, ".MP3")) {
        return LoadMP3File(fileName, outData);
    }
    else {
        return LoadWavFile(fileName, outData);
    }
}

//==============================================================================
// 内部関数：音量クランプ
//==============================================================================
static float ClampVolume(float volume) {
    if (volume < 0.0f) return 0.0f;
    if (volume > 1.0f) return 1.0f;
    return volume;
}

//==============================================================================
// 内部関数：再生状態取得
//==============================================================================
static bool IsPlaying(AudioID id) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded || g_audioData[idx].sourceVoice == nullptr) return false;

    XAUDIO2_VOICE_STATE state;
    g_audioData[idx].sourceVoice->GetState(&state);
    return state.BuffersQueued > 0;
}

//==============================================================================
// 内部関数：BGM音量適用
//==============================================================================
static void ApplyBGMVolume(AudioID id, float individualVolume, float fadeMultiplier = 1.0f) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded || g_audioData[idx].sourceVoice == nullptr) return;

    float volume = g_masterVolume * g_bgmVolume * individualVolume * fadeMultiplier;
    g_audioData[idx].sourceVoice->SetVolume(ClampVolume(volume));
}

//==============================================================================
// 内部関数：BGM再生（内部用）
//==============================================================================
static void PlayBGMInternal(AudioID id, float volume, float fadeMultiplier = 1.0f) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    g_audioData[idx].sourceVoice->Stop();
    g_audioData[idx].sourceVoice->FlushSourceBuffers();

    XAUDIO2_BUFFER buf = {};
    buf.AudioBytes = g_audioData[idx].length;
    buf.pAudioData = g_audioData[idx].soundData;
    buf.PlayBegin = 0;
    buf.PlayLength = g_audioData[idx].playLength;
    buf.LoopBegin = 0;
    buf.LoopLength = g_audioData[idx].playLength;
    buf.LoopCount = XAUDIO2_LOOP_INFINITE;

    g_audioData[idx].sourceVoice->SubmitSourceBuffer(&buf, nullptr);
    ApplyBGMVolume(id, volume, fadeMultiplier);
    g_audioData[idx].sourceVoice->Start();
}

//==============================================================================
// 公開関数：初期化/終了
//==============================================================================
void Audio_Initialize() {
    // Media Foundation初期化
    HRESULT hr = MFStartup(MF_VERSION);
    g_mfInitialized = SUCCEEDED(hr);

    // XAudio2初期化
    hr = XAudio2Create(&g_xAudio, 0);
    assert(SUCCEEDED(hr));

    hr = g_xAudio->CreateMasteringVoice(&g_masteringVoice);
    assert(SUCCEEDED(hr));

    // 初期化時は個別音量を 1.0 にしておく
    for (int i = 0; i < static_cast<int>(AudioID::MAX); ++i) {
        g_audioVolume[i] = 1.0f;
    }

    // s_audioList を使って全音声ファイル読み込み
    for (const auto& entry : s_audioList) {
        int idx = static_cast<int>(entry.id);
        if (LoadAudioFile(entry.path, &g_audioData[idx])) {
            g_audioData[idx].isBGM = entry.isBGM;
        }
    }

    // 状態初期化
    g_currentBGM = AudioID::MAX;
    g_nextBGM = AudioID::MAX;
    g_currentBGMVolume = 1.0f;
    g_nextBGMVolume = 1.0f;
    g_bgmPaused = false;
    g_fadeState = FadeState::NONE;
    g_masterVolume = 1.0f;
    g_bgmVolume = 1.0f;
    g_seVolume = 1.0f;
}

void Audio_Finalize() {
    for (int i = 0; i < static_cast<int>(AudioID::MAX); i++) {
        if (g_audioData[i].sourceVoice) {
            g_audioData[i].sourceVoice->Stop();
            g_audioData[i].sourceVoice->DestroyVoice();
            g_audioData[i].sourceVoice = nullptr;
        }
        if (g_audioData[i].soundData) {
            delete[] g_audioData[i].soundData;
            g_audioData[i].soundData = nullptr;
        }
        g_audioData[i].isLoaded = false;
    }

    if (g_masteringVoice) {
        g_masteringVoice->DestroyVoice();
        g_masteringVoice = nullptr;
    }

    if (g_xAudio) {
        g_xAudio->Release();
        g_xAudio = nullptr;
    }

    // Media Foundation終了
    if (g_mfInitialized) {
        MFShutdown();
        g_mfInitialized = false;
    }
}

void Audio_Update() {
    if (g_fadeState == FadeState::NONE) return;

    float dt = static_cast<float>(TimeManager::GetInstance().GetElapsedTime());
    g_fadeTimer -= dt;

    if (g_fadeTimer <= 0.0f) {
        g_fadeTimer = 0.0f;

        switch (g_fadeState) {
        case FadeState::FADE_IN:
            if (g_currentBGM != AudioID::MAX) {
                ApplyBGMVolume(g_currentBGM, g_currentBGMVolume, 1.0f);
            }
            break;

        case FadeState::FADE_OUT:
            if (g_currentBGM != AudioID::MAX) {
                int idx = static_cast<int>(g_currentBGM);
                g_audioData[idx].sourceVoice->Stop();
                g_audioData[idx].sourceVoice->FlushSourceBuffers();
                g_currentBGM = AudioID::MAX;
            }
            break;

        case FadeState::CROSS_FADE:
            if (g_currentBGM != AudioID::MAX) {
                int idx = static_cast<int>(g_currentBGM);
                g_audioData[idx].sourceVoice->Stop();
                g_audioData[idx].sourceVoice->FlushSourceBuffers();
            }
            g_currentBGM = g_nextBGM;
            g_currentBGMVolume = g_nextBGMVolume;
            g_nextBGM = AudioID::MAX;
            if (g_currentBGM != AudioID::MAX) {
                ApplyBGMVolume(g_currentBGM, g_currentBGMVolume, 1.0f);
            }
            break;

        default:
            break;
        }

        g_fadeState = FadeState::NONE;
    }
    else {
        float ratio = g_fadeTimer / g_fadeDuration;

        switch (g_fadeState) {
        case FadeState::FADE_IN:
            if (g_currentBGM != AudioID::MAX) {
                ApplyBGMVolume(g_currentBGM, g_currentBGMVolume, 1.0f - ratio);
            }
            break;

        case FadeState::FADE_OUT:
            if (g_currentBGM != AudioID::MAX) {
                ApplyBGMVolume(g_currentBGM, g_currentBGMVolume, ratio);
            }
            break;

        case FadeState::CROSS_FADE:
            if (g_currentBGM != AudioID::MAX) {
                ApplyBGMVolume(g_currentBGM, g_currentBGMVolume, ratio);
            }
            if (g_nextBGM != AudioID::MAX) {
                ApplyBGMVolume(g_nextBGM, g_nextBGMVolume, 1.0f - ratio);
            }
            break;

        default:
            break;
        }
    }
}

//==============================================================================
// 公開関数：BGM操作
//==============================================================================
void Audio_PlayBGM(AudioID id, float volume) {
    Audio_StopBGM();

    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    PlayBGMInternal(id, volume);
    g_currentBGM = id;
    g_currentBGMVolume = volume;
    g_bgmPaused = false;
    g_fadeState = FadeState::NONE;
}

void Audio_StopBGM() {
    if (g_currentBGM == AudioID::MAX) return;

    int idx = static_cast<int>(g_currentBGM);
    if (g_audioData[idx].sourceVoice) {
        g_audioData[idx].sourceVoice->Stop();
        g_audioData[idx].sourceVoice->FlushSourceBuffers();
    }

    g_currentBGM = AudioID::MAX;
    g_bgmPaused = false;
    g_fadeState = FadeState::NONE;
}

void Audio_PauseBGM() {
    if (g_currentBGM == AudioID::MAX || g_bgmPaused) return;

    int idx = static_cast<int>(g_currentBGM);
    if (g_audioData[idx].sourceVoice) {
        g_audioData[idx].sourceVoice->Stop();
    }
    g_bgmPaused = true;
}

void Audio_ResumeBGM() {
    if (g_currentBGM == AudioID::MAX || !g_bgmPaused) return;

    int idx = static_cast<int>(g_currentBGM);
    if (g_audioData[idx].sourceVoice) {
        g_audioData[idx].sourceVoice->Start();
    }
    g_bgmPaused = false;
}

void Audio_FadeInBGM(AudioID id, float duration) {
    Audio_StopBGM();

    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    PlayBGMInternal(id, 1.0f, 0.0f);
    g_currentBGM = id;
    g_currentBGMVolume = 1.0f;
    g_bgmPaused = false;

    g_fadeState = FadeState::FADE_IN;
    g_fadeTimer = duration;
    g_fadeDuration = duration;
}

void Audio_FadeOutBGM(float duration) {
    if (g_currentBGM == AudioID::MAX) return;

    g_fadeState = FadeState::FADE_OUT;
    g_fadeTimer = duration;
    g_fadeDuration = duration;
}

void Audio_CrossFadeBGM(AudioID id, float duration) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    PlayBGMInternal(id, 1.0f, 0.0f);
    g_nextBGM = id;
    g_nextBGMVolume = 1.0f;

    g_fadeState = FadeState::CROSS_FADE;
    g_fadeTimer = duration;
    g_fadeDuration = duration;
}

//==============================================================================
// 公開関数：SE操作
//==============================================================================
void Audio_PlaySE(AudioID id, float volume) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    g_audioData[idx].sourceVoice->Stop();
    g_audioData[idx].sourceVoice->FlushSourceBuffers();

    XAUDIO2_BUFFER buf = {};
    buf.AudioBytes = g_audioData[idx].length;
    buf.pAudioData = g_audioData[idx].soundData;
    buf.PlayBegin = 0;
    buf.PlayLength = g_audioData[idx].playLength;

    g_audioData[idx].sourceVoice->SubmitSourceBuffer(&buf, nullptr);

    float finalVolume = g_masterVolume * g_seVolume * volume;
    g_audioData[idx].sourceVoice->SetVolume(ClampVolume(finalVolume));

    g_audioData[idx].sourceVoice->Start();
}

void Audio_StopSE(AudioID id) {
    int idx = static_cast<int>(id);
    if (!g_audioData[idx].isLoaded) return;

    if (g_audioData[idx].sourceVoice) {
        g_audioData[idx].sourceVoice->Stop();
        g_audioData[idx].sourceVoice->FlushSourceBuffers();
    }
}

void Audio_StopAllSE() {
    for (int i = 0; i < static_cast<int>(AudioID::MAX); i++) {
        if (!g_audioData[i].isBGM && g_audioData[i].isLoaded) {
            if (g_audioData[i].sourceVoice) {
                g_audioData[i].sourceVoice->Stop();
                g_audioData[i].sourceVoice->FlushSourceBuffers();
            }
        }
    }
}

//==============================================================================
// 公開関数：個別音量設定/取得（追加）
//==============================================================================
void Audio_SetSoundVolume(AudioID id, float volume) {
    int idx = static_cast<int>(id);
    float v = ClampVolume(volume);
    g_audioVolume[idx] = v;

    if (!g_audioData[idx].isLoaded) return;

    if (g_audioData[idx].isBGM) {
        if (g_currentBGM == id) {
            g_currentBGMVolume = v;
            if (g_fadeState == FadeState::NONE) {
                ApplyBGMVolume(id, g_currentBGMVolume);
            }
            else {
                ApplyBGMVolume(id, g_currentBGMVolume);
            }
        }
        if (g_nextBGM == id) {
            g_nextBGMVolume = v;
        }
    }
    else {
        if (g_audioData[idx].sourceVoice) {
            float finalVolume = g_masterVolume * g_seVolume * v;
            g_audioData[idx].sourceVoice->SetVolume(ClampVolume(finalVolume));
        }
    }
}

float Audio_GetSoundVolume(AudioID id) {
    return g_audioVolume[static_cast<int>(id)];
}

//==============================================================================
// 公開関数：音量設定
//==============================================================================
void Audio_SetMasterVolume(float volume) {
    g_masterVolume = ClampVolume(volume);

    if (g_currentBGM != AudioID::MAX && g_fadeState == FadeState::NONE) {
        ApplyBGMVolume(g_currentBGM, g_currentBGMVolume);

        // 全再生中SEに対しても即反映（任意）
        for (int i = 0; i < static_cast<int>(AudioID::MAX); i++) {
            if (!g_audioData[i].isBGM && g_audioData[i].isLoaded && g_audioData[i].sourceVoice) {
                float final = g_masterVolume * g_seVolume * g_audioVolume[i];
                g_audioData[i].sourceVoice->SetVolume(ClampVolume(final));
            }
        }
    }
}

void Audio_SetBGMVolume(float volume) {
    g_bgmVolume = ClampVolume(volume);

    if (g_currentBGM != AudioID::MAX && g_fadeState == FadeState::NONE) {
        ApplyBGMVolume(g_currentBGM, g_currentBGMVolume);
    }
}

void Audio_SetSEVolume(float volume) {
    g_seVolume = ClampVolume(volume);

    // 再生中のSEに即反映
    for (int i = 0; i < static_cast<int>(AudioID::MAX); i++) {
        if (!g_audioData[i].isBGM && g_audioData[i].isLoaded && g_audioData[i].sourceVoice) {
            float final = g_masterVolume * g_seVolume * g_audioVolume[i];
            g_audioData[i].sourceVoice->SetVolume(ClampVolume(final));
        }
    }

}

float Audio_GetMasterVolume() {
    return g_masterVolume;
}

float Audio_GetBGMVolume() {
    return g_bgmVolume;
}

float Audio_GetSEVolume() {
    return g_seVolume;
}

//==============================================================================
// 公開関数：状態取得
//==============================================================================
bool Audio_IsPlayingBGM() {
    if (g_currentBGM == AudioID::MAX) return false;
    return IsPlaying(g_currentBGM) && !g_bgmPaused;
}

bool Audio_IsPlayingSE(AudioID id) {
    return IsPlaying(id);
}
