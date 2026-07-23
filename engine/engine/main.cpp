#define _CRT_SECURE_NO_WARNINGS
#include<iostream>
#include<random>
#include <fstream>
#include <cmath>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <ctime>
#include <graphics.h>
#include <conio.h>
#include <vector>
#include <string>
#include <map>
using namespace std;

const double PI_VAL = 3.14;

/*————————————————————*/
/*————————CONSTANTS————————*/
/*————————————————————*/
const int SIM_STEP_MS = 5;
const int FUEL_CAPACITY_KG = 20000;
const int RPM_RATED_MAX = 40000;
const double TEMP_AMBIENT_C = 20.0;

// Colors
const COLORREF COL_GRAY = RGB(128, 128, 128);
const COLORREF COL_AMBER = RGB(255, 191, 0);

/*————————————————————*/
/*————————DATA TYPES————————*/
/*————————————————————*/

enum AlarmCode
{
    ERR_RPM_L1, ERR_RPM_L2, ERR_RPM_R1, ERR_RPM_R2,
    ERR_EGT_L1, ERR_EGT_L2, ERR_EGT_R1, ERR_EGT_R2,
    ERR_RPM_L_SYS, ERR_RPM_R_SYS, ERR_EGT_L_SYS, ERR_EGT_R_SYS,
    ERR_RPM_DUAL_CRIT, ERR_EGT_DUAL_CRIT,
    WARN_FUEL_LOW, ERR_FUEL_SENS, WARN_FUEL_FLOW_HIGH,
    WARN_OVERSPEED, CRIT_OVERSPEED,
    WARN_OVERTEMP_START, CRIT_OVERTEMP_START, WARN_OVERTEMP_RUN, CRIT_OVERTEMP_RUN
};

struct SimState
{
    double rpmL[2];
    double rpmR[2];
    double egtL[2];
    double egtR[2];
    double fuelQty;
    double fuelFlow;

    double tgtRpmL;
    double tgtRpmR;
    double tgtEgtL;
    double tgtEgtR;
    double tgtFuelFlow;

    SimState() :
        tgtRpmL(0.95 * RPM_RATED_MAX),
        tgtRpmR(0.95 * RPM_RATED_MAX),
        tgtEgtL(735),
        tgtEgtR(735),
        tgtFuelFlow(43)
    {
    }
};

struct GaugeInfo
{
    LPCTSTR label;
    double currentVal;
    double maxAngle = 210;
    double minAngle = 0;
    double maxVal;
    double minVal;
    double centerX;
    double centerY;
    double rad;
    COLORREF faceColor;

    GaugeInfo(LPCTSTR label, double currentVal, double maxVal, double minVal, double centerX, double centerY, double rad, COLORREF faceColor) :
        label(label), currentVal(currentVal), maxVal(maxVal), minVal(minVal), centerX(centerX), centerY(centerY), rad(rad), faceColor(faceColor)
    {
    }
};

/*————————————————————*/
/*————————GLOBALS————————*/
/*————————————————————*/
bool g_sysInit = true;
bool g_sysStartupPhase1 = false;
bool g_sysStartupPhase2 = false;
bool g_sysStable = false;
bool g_sysShutdown = false;

/*————————————————————*/
/*————————HELPERS————————*/
/*————————————————————*/

double calcRandNoise(double range)
{
    return ((rand() / (double)RAND_MAX) * 2 - 1) * range;
}

double valToAngle(double value, double max, double min, double maxDegree, double minDegree) {
    double Degree = (maxDegree - minDegree) * value / (max - min);
    return Degree;
}

string alarmToStr(AlarmCode code)
{
    switch (code)
    {
    case ERR_RPM_L1: return "N1_1Fail";
    case ERR_RPM_L2: return "N1_2Fail";
    case ERR_RPM_R1: return "N2_1Fail";
    case ERR_RPM_R2: return "N2_2Fail";
    case ERR_EGT_L1: return "T1_1Fail";
    case ERR_EGT_L2: return "T1_2Fail";
    case ERR_EGT_R1: return "T2_1Fail";
    case ERR_EGT_R2: return "T2_2Fail";
    case ERR_RPM_L_SYS: return "N1Fail";
    case ERR_RPM_R_SYS: return "N2Fail";
    case ERR_EGT_L_SYS: return "T1Fail";
    case ERR_EGT_R_SYS: return "T2Fail";
    case ERR_RPM_DUAL_CRIT: return "N1andN2Fail";
    case ERR_EGT_DUAL_CRIT: return "T1andT2Fail";
    case WARN_FUEL_LOW: return "LowFuel";
    case ERR_FUEL_SENS: return "FuelSFail";
    case WARN_FUEL_FLOW_HIGH: return "OverFF";
    case WARN_OVERSPEED: return "OverSpd1";
    case CRIT_OVERSPEED: return "OverSpd2";
    case WARN_OVERTEMP_START: return "OverTemp1";
    case CRIT_OVERTEMP_START: return "OverTemp2";
    case WARN_OVERTEMP_RUN: return "OverTemp3";
    case CRIT_OVERTEMP_RUN: return "OverTemp4";
    }
    return "UNKNOWN";
}

/*————————————————————*/
/*————————LOGIC————————*/
/*————————————————————*/

void cmdThrustInc(SimState& state)
{
    state.fuelFlow += 1;

    if (g_sysStable)
    {
        double factor = 1.03 + (rand() % 3) * 0.01;
        state.tgtRpmL *= factor;
        state.tgtRpmR *= factor;
        state.tgtEgtL *= factor;
        state.tgtEgtR *= factor;
        state.tgtFuelFlow += 1;
    }
    for (int i = 0; i < 2; ++i)
    {
        state.rpmL[i] = max(0.0, state.rpmL[i] + state.rpmL[i] * (0.03 + (rand() % 3) * 0.01));
        state.rpmR[i] = max(0.0, state.rpmR[i] + state.rpmR[i] * (0.03 + (rand() % 3) * 0.01));
        state.egtL[i] = max(TEMP_AMBIENT_C, state.egtL[i] + state.egtL[i] * (0.03 + (rand() % 3) * 0.01));
        state.egtR[i] = max(TEMP_AMBIENT_C, state.egtR[i] + state.egtR[i] * (0.03 + (rand() % 3) * 0.01));
    }
}

void cmdThrustDec(SimState& state)
{
    if (g_sysStable)
    {
        double factor = 1.00 - (0.03 + (rand() % 3) * 0.01);
        state.tgtRpmL *= factor;
        state.tgtRpmR *= factor;
        state.tgtEgtL *= factor;
        state.tgtEgtR *= factor;
        state.fuelFlow = max(0.0, state.fuelFlow - 1);
    }
    for (int i = 0; i < 2; ++i)
    {
        state.rpmL[i] = max(0.0, state.rpmL[i] - state.rpmL[i] * (0.03 + (rand() % 3) * 0.01));
        state.rpmR[i] = max(0.0, state.rpmR[i] - state.rpmR[i] * (0.03 + (rand() % 3) * 0.01));
        state.egtL[i] = max(TEMP_AMBIENT_C, state.egtL[i] - state.egtL[i] * (0.03 + (rand() % 3) * 0.01));
        state.egtR[i] = max(TEMP_AMBIENT_C, state.egtR[i] - state.egtR[i] * (0.03 + (rand() % 3) * 0.01));
    }
}

void monitorSysHealth(SimState& state, bool& bInit, bool& bStart1, bool& bStart2, bool& bStable, bool& bStop,
    vector<AlarmCode>& activeAlarms, std::map<AlarmCode, double>& alarmTimeMap, double currTime, ofstream& logStream, std::map<AlarmCode, double>& lastLogTime)
{
    bool sRpmL0 = true, sRpmL1 = true, sRpmR0 = true, sRpmR1 = true;
    bool sEgtL0 = true, sEgtL1 = true, sEgtR0 = true, sEgtR1 = true;

    if (state.rpmL[0] > 1.25 * RPM_RATED_MAX) sRpmL1 = false;
    if (state.rpmL[1] > 1.25 * RPM_RATED_MAX) sRpmL1 = false;
    if (state.rpmR[0] > 1.25 * RPM_RATED_MAX) sRpmR0 = false;
    if (state.rpmR[1] > 1.25 * RPM_RATED_MAX) sRpmR1 = false;
    if (state.egtL[0] > 1200 || state.egtL[0] < -5) sEgtL0 = false;
    if (state.egtL[1] > 1200 || state.egtL[1] < -5) sEgtL1 = false;
    if (state.egtR[0] > 1200 || state.egtR[0] < -5) sEgtR0 = false;
    if (state.egtR[1] > 1200 || state.egtR[1] < -5) sEgtR1 = false;

    auto recordAlarm = [&](AlarmCode code) {
        if (lastLogTime.find(code) == lastLogTime.end() || currTime - lastLogTime[code] >= 5.0) {
            activeAlarms.push_back(code);
            alarmTimeMap[code] = currTime;
            logStream << currTime << "s: " << alarmToStr(code) << endl;
            lastLogTime[code] = currTime;
        }
        };

    if (!sRpmL0 && !sRpmL1 && !sRpmR0 && !sRpmR1)
    {
        bStop = true; bStart1 = false; bStart2 = false; bStable = false;
        recordAlarm(ERR_RPM_DUAL_CRIT);
    }
    else if (!sRpmL0 && !sRpmL1) recordAlarm(ERR_RPM_L_SYS);
    else if (!sRpmR0 && !sRpmR1) recordAlarm(ERR_RPM_R_SYS);
    else if (!sRpmL0) recordAlarm(ERR_RPM_L1);
    else if (!sRpmL1) recordAlarm(ERR_RPM_L2);
    else if (!sRpmR0) recordAlarm(ERR_RPM_R1);
    else if (!sRpmR1) recordAlarm(ERR_RPM_R2);

    if (!sEgtL0 && !sEgtL1 && !sEgtR0 && !sEgtR1)
    {
        bStop = true; bStart1 = false; bStart2 = false; bStable = false;
        recordAlarm(ERR_EGT_DUAL_CRIT);
    }
    else if (!sEgtL0 && !sEgtL1) recordAlarm(ERR_EGT_L_SYS);
    else if (!sEgtR0 && !sEgtR1) recordAlarm(ERR_EGT_R_SYS);
    else if (!sEgtL0) recordAlarm(ERR_EGT_L1);
    else if (!sEgtL1) recordAlarm(ERR_EGT_L2);
    else if (!sEgtR0) recordAlarm(ERR_EGT_R1);
    else if (!sEgtR1) recordAlarm(ERR_EGT_R2);

    if (state.fuelQty <= 1000 && state.fuelQty > 0) recordAlarm(WARN_FUEL_LOW);
    else if (state.fuelQty <= 0)
    {
        bStop = true; bStart1 = false; bStart2 = false; bStable = false;
        state.fuelQty = 0;
        recordAlarm(ERR_FUEL_SENS);
    }
    if (state.fuelFlow > 50) recordAlarm(WARN_FUEL_FLOW_HIGH);

    double avgRpm = (state.rpmL[0] + state.rpmL[0] + state.rpmR[0] + state.rpmL[1]) / 4;
    if (avgRpm > 1.05 * RPM_RATED_MAX && avgRpm <= 1.20 * RPM_RATED_MAX) recordAlarm(WARN_OVERSPEED);
    else if (avgRpm > 1.20 * RPM_RATED_MAX)
    {
        bStop = true; bStart1 = false; bStart2 = false; bStable = false;
        recordAlarm(CRIT_OVERSPEED);
    }

    double avgEgt = (state.egtL[0] + state.egtL[1] + state.egtR[0] + state.egtR[1]) / 4;
    if (bStart1 || bStart2)
    {
        if (avgEgt > 1000)
        {
            bStop = true; bStart1 = false; bStart2 = false; bStable = false;
            recordAlarm(CRIT_OVERTEMP_START);
        }
        else if (avgEgt > 850 && avgEgt <= 1000) recordAlarm(WARN_OVERTEMP_START);
    }
    else if (bStable)
    {
        if (avgEgt > 1100)
        {
            bStop = true; bStart1 = false; bStart2 = false; bStable = false;
            recordAlarm(CRIT_OVERTEMP_RUN);
        }
        else if (avgEgt > 950 && avgEgt <= 1100) recordAlarm(WARN_OVERTEMP_RUN);
    }
}

void updatePhysicsModel(SimState& state, bool& bInit, bool& bStart1, bool& bStart2, bool& bStable, bool& bStop, const vector<AlarmCode>& alarms)
{
    static double phaseTimer = 0.0;
    if (bInit)
    {
        for (int i = 0; i < 2; ++i)
        {
            state.rpmL[i] = 0;
            state.rpmR[i] = 0;
            state.egtL[i] = TEMP_AMBIENT_C;
            state.egtR[i] = TEMP_AMBIENT_C;
        }
        phaseTimer = 0.0;

        state.tgtRpmL = 0.95 * RPM_RATED_MAX;
        state.tgtRpmR = 0.95 * RPM_RATED_MAX;
        state.tgtEgtL = 735;
        state.tgtEgtR = 735;
        state.tgtFuelFlow = 43;
    }
    else if (bStart1)
    {
        for (int i = 0; i < 2; ++i)
        {
            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[0] = 10000 * phaseTimer + calcRandNoise(state.rpmL[0] * 0.005);
            else state.rpmL[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[1] = 10000 * phaseTimer + calcRandNoise(state.rpmL[1] * 0.005);
            else state.rpmL[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[0] = 10000 * phaseTimer + calcRandNoise(state.rpmR[0] * 0.005);
            else state.rpmR[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[1] = 10000 * phaseTimer + calcRandNoise(state.rpmR[1] * 0.005);
            else state.rpmR[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[0] = 900;
                else state.egtL[0] = TEMP_AMBIENT_C + calcRandNoise(state.egtL[0] * 0.005);
            }
            else state.egtL[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[1] = 900;
                else state.egtL[1] = TEMP_AMBIENT_C + calcRandNoise(state.egtL[1] * 0.005);
            }
            else state.egtL[1] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[0] = 900;
                else state.egtR[0] = TEMP_AMBIENT_C + calcRandNoise(state.egtR[0] * 0.005);
            }
            else state.egtR[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[1] = 900;
                else state.egtR[1] = TEMP_AMBIENT_C + calcRandNoise(state.egtR[1] * 0.005);
            }
            else state.egtR[1] = TEMP_AMBIENT_C;

            state.rpmL[i] = max(0.0, state.rpmL[i]);
            state.rpmR[i] = max(0.0, state.rpmR[i]);
            state.egtL[i] = max(TEMP_AMBIENT_C, state.egtL[i]);
            state.egtR[i] = max(TEMP_AMBIENT_C, state.egtR[i]);
        }
        state.fuelFlow = 5 * phaseTimer + calcRandNoise(state.fuelFlow * 0.005);

        if (phaseTimer >= 2.0)
        {
            bStart1 = false;
            bStart2 = true;
            phaseTimer = 0.0;
        }
        phaseTimer += SIM_STEP_MS / 1000.0;
    }
    else if (bStart2)
    {
        for (int i = 0; i < 2; ++i)
        {
            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[0] = (23000 * log(phaseTimer + 1) + 20000) + calcRandNoise(state.rpmL[0] * 0.005);
            else state.rpmL[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[1] = (23000 * log(phaseTimer + 1) + 20000) + calcRandNoise(state.rpmL[1] * 0.005);
            else state.rpmL[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[0] = (23000 * log(phaseTimer + 1) + 20000) + calcRandNoise(state.rpmR[0] * 0.005);
            else state.rpmR[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[1] = (23000 * log(phaseTimer + 1) + 20000) + calcRandNoise(state.rpmR[1] * 0.005);
            else state.rpmR[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtL[0] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtL[0] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[0] = 900;
                else state.egtL[0] = 900 * log(phaseTimer + 1) + TEMP_AMBIENT_C + calcRandNoise(state.egtL[0] * 0.005);
            }
            else state.egtL[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtL[1] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtL[1] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[1] = 900;
                else state.egtL[1] = 900 * log(phaseTimer + 1) + TEMP_AMBIENT_C + calcRandNoise(state.egtL[1] * 0.005);
            }
            else state.egtL[1] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtR[0] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtR[0] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[0] = 900;
                else state.egtR[0] = 900 * log(phaseTimer + 1) + TEMP_AMBIENT_C + calcRandNoise(state.egtR[0] * 0.005);
            }
            else state.egtR[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtR[1] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtR[1] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[1] = 900;
                else state.egtR[1] = 900 * log(phaseTimer + 1) + TEMP_AMBIENT_C + calcRandNoise(state.egtR[1] * 0.005);
            }
            else state.egtR[1] = TEMP_AMBIENT_C;
        }
        state.fuelFlow = 42 * log(phaseTimer + 1) + 10 + calcRandNoise(state.fuelFlow * 0.005);

        if ((state.rpmL[0] / RPM_RATED_MAX >= 0.95 && state.rpmR[0] / RPM_RATED_MAX >= 0.95) ||
            (state.rpmL[1] / RPM_RATED_MAX >= 0.95 && state.rpmR[1] / RPM_RATED_MAX >= 0.95))
        {
            bStart2 = false;
            bStable = true;
            phaseTimer = 0.0;
        }
        phaseTimer += SIM_STEP_MS / 1000.0;
    }
    else if (bStable)
    {
        for (int i = 0; i < 2; ++i)
        {
            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[0] = state.tgtRpmL + calcRandNoise(state.tgtRpmL * 0.03);
            else state.rpmL[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_L_SYS) == alarms.end())
                state.rpmL[1] = state.tgtRpmL + calcRandNoise(state.tgtRpmL * 0.03);
            else state.rpmL[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[0] = state.tgtRpmR + calcRandNoise(state.tgtRpmR * 0.03);
            else state.rpmR[0] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_RPM_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_RPM_R_SYS) == alarms.end())
                state.rpmR[1] = state.tgtRpmR + calcRandNoise(state.tgtRpmR * 0.03);
            else state.rpmR[1] = 0;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtL[0] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtL[0] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[0] = 900;
                else state.egtL[0] = state.tgtEgtL + calcRandNoise(state.tgtEgtL * 0.03);
            }
            else state.egtL[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_L2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_L_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtL[1] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtL[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtL[1] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtL[1] = 900;
                else state.egtL[1] = state.tgtEgtL + calcRandNoise(state.tgtEgtL * 0.03);
            }
            else state.egtL[1] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R1) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtR[0] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[0] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtR[0] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[0] = 900;
                else state.egtR[0] = state.tgtEgtR + calcRandNoise(state.tgtEgtR * 0.03);
            }
            else state.egtR[0] = TEMP_AMBIENT_C;

            if (std::find(alarms.begin(), alarms.end(), ERR_EGT_R2) == alarms.end() && std::find(alarms.begin(), alarms.end(), ERR_EGT_R_SYS) == alarms.end())
            {
                if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_RUN) != alarms.end()) state.egtR[1] = 1200;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_RUN) != alarms.end()) state.egtR[1] = 1000;
                else if (std::find(alarms.begin(), alarms.end(), CRIT_OVERTEMP_START) != alarms.end()) state.egtR[1] = 1100;
                else if (std::find(alarms.begin(), alarms.end(), WARN_OVERTEMP_START) != alarms.end()) state.egtR[1] = 900;
                else state.egtR[1] = state.tgtEgtR + calcRandNoise(state.tgtEgtR * 0.03);
            }
            else state.egtR[1] = TEMP_AMBIENT_C;
        }
        state.fuelFlow = state.tgtFuelFlow + calcRandNoise(state.tgtFuelFlow * 0.03);
    }
    else if (bStop)
    {
        const double decay = 0.90;
        const double randFact = 0.01;

        bool allStopped = true;
        for (int i = 0; i < 2; ++i)
        {
            if (state.rpmL[i] > 0 || state.rpmR[i] > 0 || state.egtL[i] > TEMP_AMBIENT_C * 1.01 || state.egtR[i] > TEMP_AMBIENT_C * 1.01)
            {
                allStopped = false;
                break;
            }
        }

        if (allStopped)
        {
            for (int i = 0; i < 2; ++i)
            {
                state.rpmL[i] = 0;
                state.rpmR[i] = 0;
                state.egtL[i] = TEMP_AMBIENT_C;
                state.egtR[i] = TEMP_AMBIENT_C;
            }
            state.fuelFlow = 0;
            bStop = false;
            bInit = true;
            phaseTimer = 0.0;
        }
        else
        {
            for (int i = 0; i < 2; ++i)
            {
                if (state.rpmL[i] > 0) state.rpmL[i] = max(0.0, state.rpmL[i] * pow(decay, phaseTimer) + (rand() % 100 - 50) * randFact);
                if (state.rpmR[i] > 0) state.rpmR[i] = max(0.0, state.rpmR[i] * pow(decay, phaseTimer) + (rand() % 100 - 50) * randFact);

                state.egtL[i] = max(TEMP_AMBIENT_C, TEMP_AMBIENT_C + (state.egtL[i] - TEMP_AMBIENT_C) * pow(decay, phaseTimer) + (rand() % 100 - 50) * randFact);
                state.egtR[i] = max(TEMP_AMBIENT_C, TEMP_AMBIENT_C + (state.egtR[i] - TEMP_AMBIENT_C) * pow(decay, phaseTimer) + (rand() % 100 - 50) * randFact);
            }
            state.fuelFlow = 0;
            phaseTimer += SIM_STEP_MS / 1000.0;
        }
    }

    state.fuelQty -= state.fuelFlow * (SIM_STEP_MS / 1000.0);
    if (state.fuelQty < 0)
    {
        state.fuelQty = 0;
        bStop = true;
    }
}

/*————————————————————*/
/*————————DRAWING HELPERS————————*/
/*————————————————————*/

COLORREF getRpmLColor(std::vector<AlarmCode> alarms) {
    if (alarms.empty()) return COL_GRAY;
    for (AlarmCode a : alarms) {
        if (a == CRIT_OVERSPEED) return RED;
        else if (a == WARN_OVERSPEED) return COL_AMBER;
    }
    return COL_GRAY;
}

COLORREF getRpmRColor(std::vector<AlarmCode> alarms) {
    if (alarms.empty()) return COL_GRAY;
    for (AlarmCode a : alarms) {
        if (a == CRIT_OVERSPEED) return RED;
        else if (a == WARN_OVERSPEED) return COL_AMBER;
    }
    return COL_GRAY;
}

COLORREF getEgtColor(std::vector<AlarmCode> alarms) {
    if (alarms.empty()) return COL_GRAY;
    for (AlarmCode a : alarms) {
        if (a == CRIT_OVERTEMP_START || a == CRIT_OVERTEMP_RUN) return RED;
        else if (a == WARN_OVERTEMP_START || a == WARN_OVERTEMP_RUN) return COL_AMBER;
    }
    return COL_GRAY;
}

COLORREF getAlarmColor(const std::vector<AlarmCode>& alarms, AlarmCode code) {
    if (std::find(alarms.begin(), alarms.end(), code) != alarms.end()) {
        switch (code) {
        case CRIT_OVERSPEED:
        case CRIT_OVERTEMP_START:
        case CRIT_OVERTEMP_RUN:
        case ERR_FUEL_SENS:
        case ERR_RPM_DUAL_CRIT:
        case ERR_EGT_DUAL_CRIT:
            return RED;
        case WARN_OVERSPEED:
        case WARN_OVERTEMP_START:
        case WARN_OVERTEMP_RUN:
        case WARN_FUEL_LOW:
        case WARN_FUEL_FLOW_HIGH:
        case ERR_RPM_L_SYS:
        case ERR_RPM_R_SYS:
        case ERR_EGT_L_SYS:
        case ERR_EGT_R_SYS:
            return COL_AMBER;
        case ERR_RPM_L1:
        case ERR_RPM_L2:
        case ERR_RPM_R1:
        case ERR_RPM_R2:
        case ERR_EGT_L1:
        case ERR_EGT_L2:
        case ERR_EGT_R1:
        case ERR_EGT_R2:
            return WHITE;
        default:
            return DARKGRAY;
        }
    }
    return DARKGRAY;
}

void renderGauge(GaugeInfo& info) {
    double x = info.centerX;
    double y = info.centerY;
    double r = info.rad;

    setcolor(WHITE);
    pie(x - r, y - r, x + r, y + r, info.maxAngle, info.minAngle);

    outtextxy(x - 25, y - 50, info.label);

    std::wstring valStr;
    valStr = std::to_wstring(info.currentVal);
    RECT valRect = { (long)x, (long)y - 25, (long)x + (long)r + 15, (long)y };
    roundrect(int(valRect.left), int(valRect.top), int(valRect.right), int(valRect.bottom), 10, 10);
    drawtext(valStr.c_str(), &valRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    setfillcolor(info.faceColor);
    double fillAng = valToAngle(info.currentVal, info.maxVal, info.minVal, info.maxAngle, info.minAngle);

    if (fillAng > 0.01 && fillAng < 350)
    {
        fillpie(x - r * 0.9, y - r * 0.9, x + r * 0.9, y + r * 0.9,
            (info.minAngle - fillAng) * 2, info.minAngle);
    }

    setcolor(WHITE);
    setlinestyle(PS_SOLID, 1);
}

void renderAlarmBtn(const std::vector<AlarmCode>& alarms, AlarmCode type, int l, int t, int r, int b, LPCTSTR txt, bool bCrit = false) {
    COLORREF fill = getAlarmColor(alarms, type);
    setfillcolor(fill);
    solidroundrect(l, t, r, b, 10, 10);

    if (bCrit) {
        setlinecolor(RED);
        setlinestyle(PS_SOLID, 3);
        roundrect(l, t, r, b, 10, 10);
        setlinestyle(PS_SOLID, 1);
        setlinecolor(WHITE);
    }

    RECT rect = { l, t, r, b };
    setbkmode(TRANSPARENT);
    drawtext(txt, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

/*————————————————————*/
/*————————MAIN RENDER————————*/
/*————————————————————*/

void renderMainUI(const SimState& state, const std::vector<AlarmCode>& alarms)
{
    cleardevice();
    settextstyle(20, 0, _T("Arial"));
    settextcolor(WHITE);

    COLORREF col;

    // Left Engine Area
    outtextxy(20, 310, _T("Left Engine"));

    col = getRpmLColor(alarms);
    GaugeInfo gL1(_T("N_L1:"), state.rpmL[0] * 100 / RPM_RATED_MAX, 125 * 100, 0.0, 100, 420, 80, col);
    renderGauge(gL1);

    col = getRpmLColor(alarms);
    GaugeInfo gL2(_T("N_L2:"), state.rpmL[1] * 100 / RPM_RATED_MAX, 125 * 100, 0.0, 300, 420, 80, col);
    renderGauge(gL2);

    col = getEgtColor(alarms);
    GaugeInfo gLT(_T("EGT_L:"), (state.egtL[0] + state.egtL[1]) / 2, 1200.0 * 100, -5.0, 200, 600, 80, col);
    renderGauge(gLT);

    // Right Engine Area
    outtextxy(440, 310, _T("Right Engine"));

    col = getRpmRColor(alarms);
    GaugeInfo gR1(_T("N_R1:"), state.rpmR[0] * 100 / RPM_RATED_MAX, 125 * 100, 0.0, 520, 420, 80, col);
    renderGauge(gR1);

    col = getRpmRColor(alarms);
    GaugeInfo gR2(_T("N_R2:"), state.rpmR[1] * 100 / RPM_RATED_MAX, 125 * 100, 0.0, 720, 420, 80, col);
    renderGauge(gR2);

    col = getEgtColor(alarms);
    GaugeInfo gRT(_T("EGT_R:"), (state.egtR[0] + state.egtR[1]) / 2, 1200.0 * 100, -5.0, 620, 600, 80, col);
    renderGauge(gRT);

    setfillcolor(WHITE);

    // Fuel Area
    double fQty = state.fuelQty;
    double fMax = 20000.0;

    setlinecolor(WHITE);
    outtextxy(830, 330, _T("Fuel Flow:"));
    roundrect(830, 350, 980, 380, 10, 10);
    wchar_t ffStr[20];
    swprintf(ffStr, 20, L"%.2f", state.fuelFlow);
    RECT flowR = { 830, 350, 980, 380 };
    drawtext(ffStr, &flowR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    outtextxy(830, 410, _T("Fuel:"));
    roundrect(830, 430, 980, 460, 10, 10);
    RECT fuelR = { 830, 430, 980, 460 };
    if (fQty == 0)
    {
        drawtext(_T("ERROR"), &fuelR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    else
    {
        wchar_t fStr[20];
        swprintf(fStr, 20, L"%.2f", fQty);
        drawtext(fStr, &fuelR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    setlinecolor(WHITE);
    rectangle(880, 480, 930, 680);
    if (fQty < 1000) setfillcolor(COL_AMBER);
    else setfillcolor(WHITE);

    solidrectangle(880, static_cast<int>(max(480, 680 - 200 * fQty / fMax)), 930, 680);

    // Controls
    rectangle(20, 10, 120, 50);
    RECT startR = { 20, 10, 120, 50 };
    drawtext(_T("Start ▶"), &startR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    rectangle(140, 10, 240, 50);
    RECT stopR = { 140, 10, 240, 50 };
    drawtext(_T("Stop ■"), &stopR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    POINT incPts[] = { {290, 10}, {260, 50}, {320, 50} };
    fillpolygon(incPts, 3);

    POINT decPts[] = { {370, 50}, {340, 10}, {400, 10} };
    fillpolygon(decPts, 3);

    if (g_sysStartupPhase1 || g_sysStartupPhase2) setfillcolor(LIGHTGRAY);
    else setfillcolor(DARKGRAY);

    solidroundrect(420, 10, 520, 50, 10, 10);
    RECT startStatR = { 420, 10, 520, 50 };
    setbkmode(TRANSPARENT);
    drawtext(_T("Start"), &startStatR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    double avgN = ((state.rpmL[0] + state.rpmL[1] + state.rpmR[0] + state.rpmR[1])) / (4.0 * RPM_RATED_MAX) * 100.0;

    if (g_sysStable && avgN >= 95.0) setfillcolor(LIGHTGRAY);
    else setfillcolor(DARKGRAY);

    solidroundrect(540, 10, 640, 50, 10, 10);
    RECT runStatR = { 540, 10, 640, 50 };
    setbkmode(TRANSPARENT);
    drawtext(_T("Run"), &runStatR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    LOGFONT f;
    gettextstyle(&f);
    f.lfHeight = 40;
    f.lfWeight = FW_HEAVY;
    _tcscpy_s(f.lfFaceName, _T("Arial"));
    settextstyle(&f);
    settextcolor(WHITE);

    RECT tR = { 660, 10, 980, 50 };
    drawtext(_T("VIRTUAL ENGINE"), &tR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void renderAlarmPanel(const std::vector<AlarmCode>& alarms)
{
    LOGFONT f;
    gettextstyle(&f);
    f.lfHeight = 16;
    _tcscpy_s(f.lfFaceName, _T("Arial"));
    f.lfQuality = ANTIALIASED_QUALITY;
    settextstyle(&f);
    settextcolor(BLACK);

    settextcolor(WHITE);
    outtextxy(20, 65, _T("Engine Speed Alarms"));
    settextcolor(BLACK);

    renderAlarmBtn(alarms, ERR_RPM_L1, 30, 90, 170, 120, _T("N1_1Fail"));
    renderAlarmBtn(alarms, ERR_RPM_L2, 180, 90, 320, 120, _T("N1_2Fail"));
    renderAlarmBtn(alarms, ERR_RPM_L_SYS, 30, 130, 170, 160, _T("N1Fail"));
    renderAlarmBtn(alarms, ERR_RPM_R1, 180, 130, 320, 160, _T("N2_1Fail"));
    renderAlarmBtn(alarms, ERR_RPM_R2, 30, 170, 170, 200, _T("N2_2Fail"));
    renderAlarmBtn(alarms, ERR_RPM_R_SYS, 180, 170, 320, 200, _T("N2Fail"));
    renderAlarmBtn(alarms, ERR_RPM_DUAL_CRIT, 30, 210, 320, 240, _T("N1andN2Fail"), true);

    settextcolor(WHITE);
    outtextxy(340, 65, _T("Temperature Alarms"));
    settextcolor(BLACK);

    renderAlarmBtn(alarms, ERR_EGT_L1, 350, 90, 490, 120, _T("T1_1Fail"));
    renderAlarmBtn(alarms, ERR_EGT_L2, 500, 90, 640, 120, _T("T1_2Fail"));
    renderAlarmBtn(alarms, ERR_EGT_L_SYS, 350, 130, 490, 160, _T("T1Fail"));
    renderAlarmBtn(alarms, ERR_EGT_R1, 500, 130, 640, 160, _T("T2_1Fail"));
    renderAlarmBtn(alarms, ERR_EGT_R2, 350, 170, 490, 200, _T("T2_2Fail"));
    renderAlarmBtn(alarms, ERR_EGT_R_SYS, 500, 170, 640, 200, _T("T2Fail"));
    renderAlarmBtn(alarms, ERR_EGT_DUAL_CRIT, 350, 210, 640, 240, _T("T1andT2Fail"), true);

    settextcolor(WHITE);
    outtextxy(660, 65, _T("System Alarms"));
    settextcolor(BLACK);

    renderAlarmBtn(alarms, WARN_FUEL_LOW, 670, 90, 810, 120, _T("LowFuel"), true);
    renderAlarmBtn(alarms, ERR_FUEL_SENS, 820, 90, 960, 120, _T("FuelSFail"));
    renderAlarmBtn(alarms, WARN_FUEL_FLOW_HIGH, 670, 130, 810, 160, _T("OverFF"));
    renderAlarmBtn(alarms, WARN_OVERSPEED, 820, 130, 960, 160, _T("OverSpd1"));
    renderAlarmBtn(alarms, CRIT_OVERSPEED, 670, 170, 810, 200, _T("OverSpd2"), true);
    renderAlarmBtn(alarms, WARN_OVERTEMP_START, 820, 170, 960, 200, _T("OverTemp1"), true);
    renderAlarmBtn(alarms, CRIT_OVERTEMP_START, 670, 210, 810, 240, _T("OverTemp2"), true);
    renderAlarmBtn(alarms, WARN_OVERTEMP_RUN, 820, 210, 960, 240, _T("OverTemp3"), true);
    renderAlarmBtn(alarms, CRIT_OVERTEMP_RUN, 670, 250, 810, 280, _T("OverTemp4"), true);
}

/*————————————————————*/
/*————————INPUT & IO————————*/
/*————————————————————*/

int processMouseInput()
{
    MOUSEMSG m = GetMouseMsg();
    switch (m.uMsg)
    {
    case WM_LBUTTONDOWN:
        if (m.x >= 20 && m.x <= 120 && m.y >= 10 && m.y <= 50) return 1;
        if (m.x >= 140 && m.x <= 240 && m.y >= 10 && m.y <= 50) return 2;
        if (m.x >= 260 && m.x <= 320 && m.y >= 10 && m.y <= 50) return 3;
        if (m.x >= 340 && m.x <= 400 && m.y >= 10 && m.y <= 50) return 4;

        if (m.x >= 30 && m.x <= 170 && m.y >= 90 && m.y <= 120) return 11;
        if (m.x >= 180 && m.x <= 320 && m.y >= 90 && m.y <= 120) return 12;
        if (m.x >= 30 && m.x <= 170 && m.y >= 130 && m.y <= 160) return 13;
        if (m.x >= 180 && m.x <= 320 && m.y >= 130 && m.y <= 160) return 14;
        if (m.x >= 30 && m.x <= 170 && m.y >= 170 && m.y <= 200) return 15;
        if (m.x >= 180 && m.x <= 320 && m.y >= 170 && m.y <= 200) return 16;
        if (m.x >= 30 && m.x <= 320 && m.y >= 210 && m.y <= 240) return 17;

        if (m.x >= 350 && m.x <= 490 && m.y >= 90 && m.y <= 120) return 21;
        if (m.x >= 500 && m.x <= 640 && m.y >= 90 && m.y <= 120) return 22;
        if (m.x >= 350 && m.x <= 490 && m.y >= 130 && m.y <= 160) return 23;
        if (m.x >= 500 && m.x <= 640 && m.y >= 130 && m.y <= 160) return 24;
        if (m.x >= 350 && m.x <= 490 && m.y >= 170 && m.y <= 200) return 25;
        if (m.x >= 500 && m.x <= 640 && m.y >= 170 && m.y <= 200) return 26;
        if (m.x >= 350 && m.x <= 640 && m.y >= 210 && m.y <= 240) return 27;

        if (m.x >= 670 && m.x <= 810 && m.y >= 90 && m.y <= 120) return 31;
        if (m.x >= 820 && m.x <= 960 && m.y >= 90 && m.y <= 120) return 32;
        if (m.x >= 670 && m.x <= 810 && m.y >= 130 && m.y <= 160) return 33;
        if (m.x >= 820 && m.x <= 960 && m.y >= 130 && m.y <= 160) return 41;
        if (m.x >= 670 && m.x <= 810 && m.y >= 170 && m.y <= 200) return 42;
        if (m.x >= 820 && m.x <= 960 && m.y >= 170 && m.y <= 200) return 51;
        if (m.x >= 670 && m.x <= 810 && m.y >= 210 && m.y <= 240) return 52;
        if (m.x >= 820 && m.x <= 960 && m.y >= 210 && m.y <= 240) return 53;
        if (m.x >= 670 && m.x <= 810 && m.y >= 250 && m.y <= 280) return 54;
    }
    return -1;
}

void logTelemetry(const SimState& state, double t, ofstream& f)
{
    f << t << ",";
    for (int i = 0; i < 2; ++i)
    {
        f << state.rpmL[i] << "," << state.rpmR[i] << "," << state.egtL[i] << "," << state.egtR[i] << ",";
    }
    f << state.fuelQty << "," << state.fuelFlow << "\n";
}

/*————————————————————*/
/*————————MAIN————————*/
/*————————————————————*/

int main()
{
    SimState simState = {};
    simState.fuelQty = FUEL_CAPACITY_KG;
    simState.fuelFlow = 0;

    std::map<AlarmCode, double> alarmTimers;
    std::map<AlarmCode, double> lastLogTime;
    vector<AlarmCode> activeAlarms;
    double totalRunTime = 0.0;
    double simTime = 0.0;

    time_t now = time(0);
    tm* ltm = localtime(&now);
    char timeBuffer[32];
    sprintf(timeBuffer, "_%04d%02d%02d_%02d%02d%02d", 1900 + ltm->tm_year, 1 + ltm->tm_mon, ltm->tm_mday, ltm->tm_hour, ltm->tm_min, ltm->tm_sec);
    string dataFileName = "engine_data" + string(timeBuffer) + ".csv";
    string logFileName = "fails" + string(timeBuffer) + ".log";

    ofstream dataLog(dataFileName);
    if (!dataLog.is_open())
    {
        cout << "Error opening data file!" << endl;
        return -1;
    }

    ofstream eventLog(logFileName);
    if (!eventLog.is_open())
    {
        cout << "Error opening log file!" << endl;
        return -1;
    }

    dataLog << "Time,N1_1,N1_2,N2_1,N2_2,T1_1,T1_2,T2_1,T2_2,C,V\n";

    initgraph(1000, 700);

    bool bPromptShown = false;

    BeginBatchDraw();

    while (true)
    {
        if (MouseHit())
        {
            int cmd = processMouseInput();
            if (cmd != -1)
            {
                if (cmd == 1)
                {
                    g_sysInit = false;
                    g_sysStartupPhase1 = true;
                    cout << "Engine Starting..." << endl;
                    bPromptShown = false;
                }
                else if (cmd == 2)
                {
                    g_sysShutdown = true;
                    g_sysStartupPhase1 = false;
                    g_sysStartupPhase2 = false;
                    g_sysStable = false;
                    cout << "Engine Stopping..." << endl;
                }
                else if (cmd == 3)
                {
                    cmdThrustInc(simState);
                    cout << "Thrust Increasing..." << endl;
                }
                else if (cmd == 4)
                {
                    cmdThrustDec(simState);
                    cout << "Thrust Decreasing..." << endl;
                }
                else if (cmd >= 11 && cmd <= 54)
                {
                    AlarmCode code;
                    switch (cmd)
                    {
                    case 11:
                        simState.rpmL[0] = 0;
                        code = ERR_RPM_L1; break;
                    case 12:
                        simState.rpmL[1] = 0;
                        code = ERR_RPM_L2; break;
                    case 13:
                        simState.rpmL[0] = 0;
                        simState.rpmL[1] = 0;
                        code = ERR_RPM_L_SYS; break;
                    case 14:
                        simState.rpmR[0] = 0;
                        code = ERR_RPM_R1; break;
                    case 15:
                        simState.rpmR[1] = 0;
                        code = ERR_RPM_R2; break;
                    case 16:
                        simState.rpmR[0] = 0;
                        simState.rpmR[1] = 0;
                        code = ERR_RPM_R_SYS; break;
                    case 17:
                        simState.rpmL[0] = 0;
                        simState.rpmL[1] = 0;
                        simState.rpmR[0] = 0;
                        simState.rpmR[1] = 0;
                        code = ERR_RPM_DUAL_CRIT; break;
                    case 21:
                        simState.egtL[0] = 0;
                        code = ERR_EGT_L1; break;
                    case 22:
                        simState.egtL[1] = 0;
                        code = ERR_EGT_L2; break;
                    case 23:
                        simState.egtL[0] = 0;
                        simState.egtL[1] = 0;
                        code = ERR_EGT_L_SYS; break;
                    case 24:
                        simState.egtR[0] = 0;
                        code = ERR_EGT_R1; break;
                    case 25:
                        simState.egtR[1] = 0;
                        code = ERR_EGT_R2; break;
                    case 26:
                        simState.egtR[0] = 0;
                        simState.egtR[1] = 0;
                        code = ERR_EGT_R_SYS; break;
                    case 27:
                        simState.egtL[0] = 0;
                        simState.egtL[1] = 0;
                        simState.egtR[0] = 0;
                        simState.egtR[1] = 0;
                        code = ERR_EGT_DUAL_CRIT; break;
                    case 31:
                        simState.fuelQty = 750;
                        code = WARN_FUEL_LOW; break;
                    case 32:
                        simState.fuelQty = 0;
                        code = ERR_FUEL_SENS; break;
                    case 33:
                        simState.fuelFlow = 55;
                        code = WARN_FUEL_FLOW_HIGH; break;
                    case 41:
                        simState.rpmL[0] = 1.1 * RPM_RATED_MAX;
                        simState.rpmL[1] = 1.1 * RPM_RATED_MAX;
                        simState.rpmR[0] = 1.1 * RPM_RATED_MAX;
                        simState.rpmR[1] = 1.1 * RPM_RATED_MAX;
                        code = WARN_OVERSPEED;
                        break;
                    case 42:
                        simState.rpmL[0] = 1.3 * RPM_RATED_MAX;
                        simState.rpmL[1] = 1.3 * RPM_RATED_MAX;
                        simState.rpmR[0] = 1.3 * RPM_RATED_MAX;
                        simState.rpmR[1] = 1.3 * RPM_RATED_MAX;
                        code = CRIT_OVERSPEED;
                        break;
                    case 51:
                        simState.egtL[0] = 900.0;
                        simState.egtL[1] = 900.0;
                        simState.egtR[0] = 900.0;
                        simState.egtR[1] = 900.0;
                        code = WARN_OVERTEMP_START;
                        break;
                    case 52:
                        simState.egtL[0] = 1100.0;
                        simState.egtL[1] = 1100.0;
                        simState.egtR[0] = 1100.0;
                        simState.egtR[1] = 1100.0;
                        code = CRIT_OVERTEMP_START; break;
                    case 53:
                        simState.egtL[0] = 1000.0;
                        simState.egtL[1] = 1000.0;
                        simState.egtR[0] = 1000.0;
                        simState.egtR[1] = 1000.0;
                        code = WARN_OVERTEMP_RUN;
                        break;
                    case 54:
                        simState.egtL[0] = 1200.0;
                        simState.egtL[1] = 1200.0;
                        simState.egtR[0] = 1200.0;
                        simState.egtR[1] = 1200.0;
                        code = CRIT_OVERTEMP_RUN;
                        break;
                    }

                    activeAlarms.push_back(code);
                    alarmTimers[code] = totalRunTime;
                    if (lastLogTime.find(code) == lastLogTime.end() || totalRunTime - lastLogTime[code] >= 5.0) {
                        eventLog << totalRunTime << "s: " << alarmToStr(code) << endl;
                        lastLogTime[code] = totalRunTime;
                    }

                    renderMainUI(simState, activeAlarms);
                    renderAlarmPanel(activeAlarms);

                    if (code == ERR_RPM_DUAL_CRIT || code == ERR_EGT_DUAL_CRIT || code == ERR_FUEL_SENS || code == CRIT_OVERSPEED || code == CRIT_OVERTEMP_START || code == CRIT_OVERTEMP_RUN)
                    {
                        g_sysShutdown = true;
                        g_sysStartupPhase1 = false;
                        g_sysStartupPhase2 = false;
                        g_sysStable = false;
                        cout << "Critical Failure. Stopping..." << endl;
                    }
                }
                else if (cmd == 0)
                {
                    break;
                }
            }
        }

        updatePhysicsModel(simState, g_sysInit, g_sysStartupPhase1, g_sysStartupPhase2, g_sysStable, g_sysShutdown, activeAlarms);

        double currT = totalRunTime;

        monitorSysHealth(simState, g_sysInit, g_sysStartupPhase1, g_sysStartupPhase2, g_sysStable, g_sysShutdown, activeAlarms, alarmTimers, currT, eventLog, lastLogTime);

        auto it = alarmTimers.begin();
        while (it != alarmTimers.end())
        {
            if (currT - it->second > 5.0)
            {
                it = alarmTimers.erase(it);
            }
            else
            {
                ++it;
            }
        }

        activeAlarms.clear();
        for (const auto& pair : alarmTimers)
        {
            activeAlarms.push_back(pair.first);
        }

        logTelemetry(simState, totalRunTime, dataLog);

        renderMainUI(simState, activeAlarms);
        renderAlarmPanel(activeAlarms);

        FlushBatchDraw();

        this_thread::sleep_for(chrono::milliseconds(SIM_STEP_MS));

        simTime += SIM_STEP_MS / 1000.0;
        totalRunTime += SIM_STEP_MS / 1000.0;

        if (g_sysInit && !g_sysStartupPhase1 && !g_sysStartupPhase2 && !g_sysStable && !g_sysShutdown)
        {
            if (!bPromptShown)
            {
                bPromptShown = true;
            }
        }
    }

    EndBatchDraw();

    dataLog.close();
    eventLog.close();

    closegraph();
    return 0;
}