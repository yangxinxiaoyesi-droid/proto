//==============================================================================
//
//  時間の管理 [time_manager.h]
//
//==============================================================================
#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

// ※全体の時間時間が変わる個別でヒットストップを付けたければ、game_objectにある物を使う
// 使い方 TimeManager::GetInstance().関数名;
// 　　　 +=,*=してvelやposに値を入れてるところ全てに調整済みの時間をかける
class TimeManager {
private:
    double m_accumulatedTime = 0.0;  // ストップウォッチの経過時間
    double m_elapsedTime = 0.0;      // 生の経過時間
    double m_scaledElapsedTime = 0.0; // 調整済みの時間
    double m_timeScale = 1.0;     // スロー度合
    bool   m_isMeasure = false;    // ストップウォッチ用
    bool   m_isPaused = false;    // ポーズ用
    bool   m_isSmoothing = false;    // スムージング用

    // ヒットストップ時間
    double m_hitStopTimer = 0.0;

    double m_targetScale = 1.0;
    double m_smoothSpeed = 1.0;

    TimeManager() = default;

public:
    static TimeManager& GetInstance() {
        static TimeManager instance;
        return instance;
    }

    // 非コピー
    TimeManager(const TimeManager&) = delete;
    TimeManager& operator=(const TimeManager&) = delete;

    // 触らない
    void Update(double elapsedTime);

    // 調整済みの時間
    const double GetScaledElapsedTime() const { return m_scaledElapsedTime; }
    // 生の時間
    const double GetElapsedTime() const { return m_elapsedTime; }
    // 時間の経過速度の割合
    const double GetTimeScale() const { return m_timeScale; }

    // スロー(時間の速さ1.0～0.0)
    void SetTimeScale(double scale) { m_timeScale = scale; }
    // スロー(指定した速さで時間をかけて指定の時間スピードになる)
    void SetTimeScaleSmooth(double target, double speed = 1.0) {
        m_targetScale = target, m_smoothSpeed = speed;
        m_isSmoothing = true;
    }

    // ポーズ(true：止まる　false：動く)
    void SetPaused(bool pause) { m_isPaused = pause; }

    // ヒットストップ(引き数時間分止まる)
    void SetHitStop(double duration) { m_hitStopTimer = duration; }

    //ストップウォッチをスタートさせる
    void WatchTimerStart() { m_isMeasure = true; }
    //ストップウォッチを止める
    void WatchTimerStop() { m_isMeasure = false; }
    //ストップウォッチの時間を取得
    double WatchGetTime() const { return m_accumulatedTime; }
    //ストップウォッチをリセット
    void WatchTimerReset() { m_accumulatedTime = 0.0; m_isMeasure = false; }
};

#endif // TIME_MANAGER_H
