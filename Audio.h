#pragma once
//==============================================================================
//
//  audio.h
//
//==============================================================================

// 音声ID（全音声をここで定義）
// 使い方：BGM_xxx / SE_xxx のように名前を追加し、Audio.cpp の一覧にパスを追加
enum class AudioID {
    // BGM
    BGM_TITLE,
	BGM_RESULT,
    // SE
    ENTER,
    MAX
};

//==============================================================================
// 初期化/終了
//==============================================================================

// 初期化（ゲーム開始時に1回）
void Audio_Initialize();

// 終了（ゲーム終了時に1回）
void Audio_Finalize();

// 更新（毎フレーム呼ぶ、フェード処理用）
void Audio_Update();

//==============================================================================
// BGM操作
//==============================================================================

// BGM再生（ループ）、volume: 0.0~1.0（省略時1.0）
void Audio_PlayBGM(AudioID id, float volume = 1.0f);

// BGM停止
void Audio_StopBGM();

// BGM一時停止
void Audio_PauseBGM();

// BGM再開
void Audio_ResumeBGM();

// BGMフェードイン再生、duration: 秒
void Audio_FadeInBGM(AudioID id, float duration);

// BGMフェードアウト停止、duration: 秒
void Audio_FadeOutBGM(float duration);

// BGMクロスフェード、duration: 秒
void Audio_CrossFadeBGM(AudioID id, float duration);

//==============================================================================
// SE操作
//==============================================================================

// SE再生（1回）、volume: 0.0~1.0（省略時1.0）
void Audio_PlaySE(AudioID id, float volume = 1.0f);

// SE停止
void Audio_StopSE(AudioID id);

// 全SE停止
void Audio_StopAllSE();

//==============================================================================
// 音量設定（0.0~1.0）
//==============================================================================

// マスター音量設定（BGM・SE両方に影響）
void Audio_SetMasterVolume(float volume);

// BGM音量設定
void Audio_SetBGMVolume(float volume);

// SE音量設定
void Audio_SetSEVolume(float volume);

// 個別音声の音量設定
void Audio_SetSoundVolume(AudioID id, float volume);

// 個別音声の音量取得
float Audio_GetSoundVolume(AudioID id);

// マスター音量取得
float Audio_GetMasterVolume();

// BGM音量取得
float Audio_GetBGMVolume();

// SE音量取得
float Audio_GetSEVolume();

//==============================================================================
// 状態取得
//==============================================================================

// BGM再生中か
bool Audio_IsPlayingBGM();

// SE再生中か
bool Audio_IsPlayingSE(AudioID id);
