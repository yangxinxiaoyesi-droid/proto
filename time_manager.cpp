//==============================================================================
//
//   time_manager.cpp
//
//==============================================================================
#include "time_manager.h"
#include <algorithm>
#include <cmath>


void TimeManager::Update(double elapsedTime) {
    if (elapsedTime > 0.05) elapsedTime = 0.05;
    if (elapsedTime < 0.0)  elapsedTime = 0.0;

    m_elapsedTime = elapsedTime;

    //ポーズ中
    if (m_isPaused) {
        m_scaledElapsedTime = 0.0;
        return;
    }


    //ヒットストップ処理
    if (m_hitStopTimer > 0.0) {
        m_hitStopTimer -= elapsedTime;

        if (m_hitStopTimer < 0.0) m_hitStopTimer = 0.0;

        m_scaledElapsedTime = 0.0;
        return;
    }

    //TimeScale のスムージング
    if (m_timeScale != m_targetScale && m_isSmoothing) {
        double diff = m_targetScale - m_timeScale;
        double move = m_smoothSpeed * elapsedTime;

        if (std::abs(diff) <= move) {
            m_timeScale = m_targetScale;
            m_isSmoothing = false;
        } else {
            m_timeScale += (diff > 0 ? move : -move);
        }
    }

    m_scaledElapsedTime = elapsedTime * m_timeScale;

    m_scaledElapsedTime = std::min(std::max(m_scaledElapsedTime, 0.0), 0.05);
}

