#include <graphics.h>
#include <conio.h>
#include <ctime>
#include <cmath>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 900;
const int CLOCK_RADIUS = 300;
const int CENTER_X = WINDOW_WIDTH / 2;
const int CENTER_Y = WINDOW_HEIGHT / 2;

// 颜色主题结构
struct ColorTheme {
    COLORREF background;
    COLORREF clockFace;
    COLORREF clockBorder;
    COLORREF innerCircle1;
    COLORREF innerCircle2;
    COLORREF hourMark;
    COLORREF minuteMark;
    COLORREF numberText;
    COLORREF centerDot;
    COLORREF hourHand;
    COLORREF minuteHand;
    COLORREF secondHand;
    COLORREF digitalText;
    COLORREF dateText;
    COLORREF brandText;
    COLORREF shadow;
    COLORREF gridLine;
};

// 时钟类
class Clock {
private:
    int centerX, centerY;
    int radius;
    int currentHour, currentMinute, currentSecond;
    bool isDarkMode; // 夜间模式标志
    ColorTheme lightTheme; // 白天主题
    ColorTheme darkTheme;  // 夜间主题

    // 初始化颜色主题
    void initThemes() {
        // 白天主题
        lightTheme.background = RGB(245, 245, 245);
        lightTheme.clockFace = RGB(255, 255, 255);
        lightTheme.clockBorder = RGB(120, 120, 120);
        lightTheme.innerCircle1 = RGB(160, 160, 160);
        lightTheme.innerCircle2 = RGB(180, 180, 180);
        lightTheme.hourMark = RGB(60, 60, 60);
        lightTheme.minuteMark = RGB(120, 120, 120);
        lightTheme.numberText = RGB(60, 60, 60);
        lightTheme.centerDot = RGB(80, 80, 80);
        lightTheme.hourHand = RGB(45, 52, 70);
        lightTheme.minuteHand = RGB(60, 70, 90);
        lightTheme.secondHand = RGB(200, 60, 60);
        lightTheme.digitalText = RGB(80, 80, 80);
        lightTheme.dateText = RGB(120, 120, 120);
        lightTheme.brandText = RGB(80, 80, 80);
        lightTheme.shadow = RGB(200, 200, 200);
        lightTheme.gridLine = RGB(240, 240, 240);

        // 夜间主题
        darkTheme.background = RGB(25, 30, 40);
        darkTheme.clockFace = RGB(40, 45, 55);
        darkTheme.clockBorder = RGB(80, 90, 110);
        darkTheme.innerCircle1 = RGB(60, 70, 85);
        darkTheme.innerCircle2 = RGB(50, 60, 75);
        darkTheme.hourMark = RGB(180, 190, 210);
        darkTheme.minuteMark = RGB(120, 130, 150);
        darkTheme.numberText = RGB(200, 210, 230);
        darkTheme.centerDot = RGB(160, 170, 190);
        darkTheme.hourHand = RGB(220, 230, 250);
        darkTheme.minuteHand = RGB(180, 190, 210);
        darkTheme.secondHand = RGB(255, 100, 100);
        darkTheme.digitalText = RGB(200, 210, 230);
        darkTheme.dateText = RGB(150, 160, 180);
        darkTheme.brandText = RGB(180, 190, 210);
        darkTheme.shadow = RGB(15, 18, 25);
        darkTheme.gridLine = RGB(30, 35, 45);
    }

    // 获取当前主题
    ColorTheme& getCurrentTheme() {
        return isDarkMode ? darkTheme : lightTheme;
    }

public:
    Clock(int x, int y, int r) : centerX(x), centerY(y), radius(r), isDarkMode(false) {
        currentHour = currentMinute = currentSecond = 0;
        initThemes();
    }

    // 切换模式
    void toggleMode() {
        isDarkMode = !isDarkMode;
    }

    // 获取当前模式
    bool getDarkMode() const {
        return isDarkMode;
    }

    // 更新时间
    void updateTime() {
        struct tm t;
        time_t now;
        time(&now);
        localtime_s(&t, &now);

        currentHour = t.tm_hour; // 24小时制
        currentMinute = t.tm_min;
        currentSecond = t.tm_sec;
    }

    // 绘制时钟表盘
    void drawClockFace() {
        ColorTheme& theme = getCurrentTheme();

        // 绘制主表盘
        setcolor(theme.clockBorder);
        setfillcolor(theme.clockFace);
        fillcircle(centerX, centerY, radius);

        // 绘制内圈装饰
        setcolor(theme.innerCircle1);
        circle(centerX, centerY, radius - 15);
        setcolor(theme.innerCircle2);
        circle(centerX, centerY, radius - 30);

        // 绘制12个小时刻度
        for (int i = 0; i < 12; i++) {
            double angle = i * 30 * M_PI / 180 - M_PI / 2;
            int x1 = centerX + (radius - 45) * cos(angle);
            int y1 = centerY + (radius - 45) * sin(angle);
            int x2 = centerX + (radius - 20) * cos(angle);
            int y2 = centerY + (radius - 20) * sin(angle);

            setcolor(theme.hourMark);
            setlinestyle(PS_SOLID, 6);
            line(x1, y1, x2, y2);
        }

        // 绘制60个分钟刻度
        for (int i = 0; i < 60; i++) {
            if (i % 5 != 0) { // 跳过小时刻度位置
                double angle = i * 6 * M_PI / 180 - M_PI / 2;
                int x1 = centerX + (radius - 30) * cos(angle);
                int y1 = centerY + (radius - 30) * sin(angle);
                int x2 = centerX + (radius - 15) * cos(angle);
                int y2 = centerY + (radius - 15) * sin(angle);

                setcolor(theme.minuteMark);
                setlinestyle(PS_SOLID, 2);
                line(x1, y1, x2, y2);
            }
        }

        // 绘制数字
        settextcolor(theme.numberText);
        settextstyle(36, 0, _T("Arial"));
        setbkmode(TRANSPARENT);

        for (int i = 1; i <= 12; i++) {
            double angle = i * 30 * M_PI / 180 - M_PI / 2;
            int x = centerX + (radius - 75) * cos(angle) - 15;
            int y = centerY + (radius - 75) * sin(angle) - 18;

            TCHAR num[3];
            _stprintf_s(num, _T("%d"), i);
            outtextxy(x, y, num);
        }

        // 绘制中心点
        setfillcolor(theme.centerDot);
        solidcircle(centerX, centerY, 12);
    }

    // 简化的抗锯齿线条绘制 - 减少模糊，保持清晰边缘
    void drawSmoothLine(int x1, int y1, int x2, int y2, COLORREF color, int thickness) {
        // 背景色用于混合
        ColorTheme& theme = getCurrentTheme();
        COLORREF bgColor = theme.background;
        int bgR = GetRValue(bgColor);
        int bgG = GetGValue(bgColor);
        int bgB = GetBValue(bgColor);
        int r = GetRValue(color);
        int g = GetGValue(color);
        int b = GetBValue(color);

        // 只在边缘添加轻微的抗锯齿效果
        // 最外层 - 20% 透明度
        int blendR1 = (int)(r * 0.2 + bgR * 0.8);
        int blendG1 = (int)(g * 0.2 + bgG * 0.8);
        int blendB1 = (int)(b * 0.2 + bgB * 0.8);
        setcolor(RGB(blendR1, blendG1, blendB1));
        setlinestyle(PS_SOLID, thickness + 2);
        line(x1, y1, x2, y2);

        // 中间层 - 50% 透明度
        int blendR2 = (int)(r * 0.5 + bgR * 0.5);
        int blendG2 = (int)(g * 0.5 + bgG * 0.5);
        int blendB2 = (int)(b * 0.5 + bgB * 0.5);
        setcolor(RGB(blendR2, blendG2, blendB2));
        setlinestyle(PS_SOLID, thickness + 1);
        line(x1, y1, x2, y2);

        // 主线条 - 100% 不透明
        setcolor(color);
        setlinestyle(PS_SOLID, thickness);
        line(x1, y1, x2, y2);
    }

    // 绘制指针形状（梯形）- 更加精致
    void drawHandShape(double angle, int length, COLORREF color, int baseWidth, int tipWidth) {
        // 计算各个点的坐标
        double cosA = cos(angle);
        double sinA = sin(angle);
        double perpCos = cos(angle + M_PI / 2);
        double perpSin = sin(angle + M_PI / 2);

        // 基部两个点
        int baseX1 = centerX + (int)(baseWidth / 2.0 * perpCos);
        int baseY1 = centerY + (int)(baseWidth / 2.0 * perpSin);
        int baseX2 = centerX - (int)(baseWidth / 2.0 * perpCos);
        int baseY2 = centerY - (int)(baseWidth / 2.0 * perpSin);

        // 尖端两个点
        int tipX1 = centerX + (int)(length * cosA + tipWidth / 2.0 * perpCos);
        int tipY1 = centerY + (int)(length * sinA + tipWidth / 2.0 * perpSin);
        int tipX2 = centerX + (int)(length * cosA - tipWidth / 2.0 * perpCos);
        int tipY2 = centerY + (int)(length * sinA - tipWidth / 2.0 * perpSin);

        // 背景色用于抗锯齿
        ColorTheme& theme = getCurrentTheme();
        COLORREF bgColor = theme.background;
        int bgR = GetRValue(bgColor);
        int bgG = GetGValue(bgColor);
        int bgB = GetBValue(bgColor);
        int r = GetRValue(color);
        int g = GetGValue(color);
        int b = GetBValue(color);

        // 绘制抗锯齿边缘
        int blendR = (int)(r * 0.3 + bgR * 0.7);
        int blendG = (int)(g * 0.3 + bgG * 0.7);
        int blendB = (int)(b * 0.3 + bgB * 0.7);

        setcolor(RGB(blendR, blendG, blendB));
        setlinestyle(PS_SOLID, 2);
        line(baseX1, baseY1, tipX1, tipY1);
        line(baseX2, baseY2, tipX2, tipY2);

        // 填充主体
        POINT pts[4] = {
            {baseX1, baseY1},
            {tipX1, tipY1},
            {tipX2, tipY2},
            {baseX2, baseY2}
        };

        setfillcolor(color);
        setlinecolor(color);
        fillpolygon(pts, 4);
    }

    // 绘制时针 - 使用梯形形状，更加优雅
    void drawHourHand() {
        ColorTheme& theme = getCurrentTheme();
        // 24小时制转换为12小时显示，使用整数分钟避免闪烁
        int displayHour = currentHour % 12;
        // 只使用整数分钟，避免每秒的微小变化导致闪烁
        double angle = (displayHour * 30.0 + currentMinute * 0.5) * M_PI / 180.0 - M_PI / 2.0;
        int length = radius - 120;

        // 绘制梯形时针：基部宽度6，尖端宽度2
        drawHandShape(angle, length, theme.hourHand, 6, 2);

        // 在时针末端添加一个小圆点装饰
        int endX = centerX + (int)(length * cos(angle) + 0.5); // 四舍五入到整数像素
        int endY = centerY + (int)(length * sin(angle) + 0.5);
        setfillcolor(theme.hourHand);
        solidcircle(endX, endY, 3);
    }

    // 绘制分针 - 使用更细的梯形形状
    void drawMinuteHand() {
        ColorTheme& theme = getCurrentTheme();
        // 减少秒针对分针的影响，使用更平滑的插值
        double angle = (currentMinute * 6.0 + currentSecond * 0.1) * M_PI / 180.0 - M_PI / 2.0;
        int length = radius - 60;

        // 绘制梯形分针：基部宽度5，尖端宽度1.5
        drawHandShape(angle, length, theme.minuteHand, 5, 2);

        // 在分针末端添加一个小圆点装饰
        int endX = centerX + (int)(length * cos(angle) + 0.5); // 四舍五入到整数像素
        int endY = centerY + (int)(length * sin(angle) + 0.5);
        setfillcolor(theme.minuteHand);
        solidcircle(endX, endY, 2);
    }

    // 绘制秒针 - 使用简化的线条
    void drawSecondHand() {
        ColorTheme& theme = getCurrentTheme();
        double angle = currentSecond * 6 * M_PI / 180 - M_PI / 2;
        int endX = centerX + (radius - 40) * cos(angle);
        int endY = centerY + (radius - 40) * sin(angle);
        int tailX = centerX - 45 * cos(angle);
        int tailY = centerY - 45 * sin(angle);

        // 使用简化的抗锯齿线条
        drawSmoothLine(tailX, tailY, endX, endY, theme.secondHand, 2);

        // 秒针末端圆点
        setfillcolor(theme.secondHand);
        solidcircle(endX, endY, 4);
    }

    // 绘制数字时钟
    void drawDigitalTime() {
        ColorTheme& theme = getCurrentTheme();
        TCHAR timeStr[20];
        // 使用24小时制显示
        _stprintf_s(timeStr, _T("%02d:%02d:%02d"),
            currentHour, currentMinute, currentSecond);

        settextcolor(theme.digitalText);
        settextstyle(54, 0, _T("Arial"));
        setbkmode(TRANSPARENT);

        int textWidth = textwidth(timeStr);
        outtextxy(centerX - textWidth / 2, centerY + radius + 25, timeStr);

        // 显示日期和星期
        struct tm t;
        time_t now;
        time(&now);
        localtime_s(&t, &now);

        // 星期数组
        const TCHAR* weekDays[] = {
            _T("星期日"), _T("星期一"), _T("星期二"), _T("星期三"),
            _T("星期四"), _T("星期五"), _T("星期六")
        };

        TCHAR dateStr[50];
        _stprintf_s(dateStr, _T("%04d-%02d-%02d %s"),
            t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, weekDays[t.tm_wday]);

        settextcolor(theme.dateText);
        settextstyle(36, 0, _T("Arial"));
        int dateWidth = textwidth(dateStr);
        outtextxy(centerX - dateWidth / 2, centerY + radius + 85, dateStr);
    }

    // 绘制背景
    void drawBackground() {
        ColorTheme& theme = getCurrentTheme();
        // 绘制纯色背景，不添加网格纹理以避免闪烁
        setbkcolor(theme.background);
        cleardevice();
    }

    // 绘制装饰元素
    void drawDecorations() {
        ColorTheme& theme = getCurrentTheme();
        // 绘制品牌标识
        settextcolor(theme.brandText);
        settextstyle(24, 0, _T("Arial"));
        setbkmode(TRANSPARENT);

        TCHAR brand[] = _T("Classic Clock");
        int brandWidth = textwidth(brand);
        outtextxy(centerX - brandWidth / 2, centerY - 100, brand);

        // 在钟表正左边显示当前模式提示
        TCHAR modeText[40];
        if (isDarkMode) {
            _stprintf_s(modeText, _T("夜间模式"));
        }
        else {
            _stprintf_s(modeText, _T("白天模式"));
        }
        settextcolor(theme.dateText);
        settextstyle(22, 0, _T("Arial"));

        // 计算文本位置：钟表正左边，垂直居中
        int textX = centerX - radius - 120;
        int textY = centerY - 10;
        outtextxy(textX, textY, modeText);

        // 在模式文字下方显示操作提示
        TCHAR clickHint[] = _T("点击切换");
        settextcolor(theme.dateText);
        settextstyle(16, 0, _T("Arial"));
        outtextxy(textX, textY + 30, clickHint);
    }

    // 绘制完整时钟
    void draw() {
        updateTime();

        // 绘制渐变背景
        drawBackground();

        drawDecorations();
        drawClockFace();
        drawHourHand();
        drawMinuteHand();
        drawSecondHand();
        drawDigitalTime();
    }
};

int main() {
    // 初始化图形窗口
    initgraph(WINDOW_WIDTH, WINDOW_HEIGHT);
    BeginBatchDraw();

    // 创建时钟对象
    Clock myClock(CENTER_X, CENTER_Y, CLOCK_RADIUS);

    int lastSecond = -1;
    bool needRedraw = true; // 标记是否需要重绘

    // 鼠标消息
    MOUSEMSG mouseMsg;

    // 主循环
    while (true) {
        struct tm t;
        time_t now;
        time(&now);
        localtime_s(&t, &now);

        // 检查鼠标消息 - 提高响应速度
        if (MouseHit()) {
            mouseMsg = GetMouseMsg();
            // 检测鼠标左键点击
            if (mouseMsg.uMsg == WM_LBUTTONDOWN) {
                // 切换模式并立即重绘
                myClock.toggleMode();
                myClock.draw();
                FlushBatchDraw();
                lastSecond = t.tm_sec; // 更新时间状态
                needRedraw = false;
                continue; // 立即继续循环，确保快速响应
            }
        }

        // 检查键盘输入（保留ESC和Q退出功能）
        if (_kbhit()) {
            char ch = _getch();
            if (ch == 27 || ch == 'q' || ch == 'Q') {
                // ESC 或 Q 退出
                break;
            }
        }

        // 当秒数改变或需要重绘时才重绘
        if (t.tm_sec != lastSecond || needRedraw) {
            myClock.draw();
            FlushBatchDraw();
            lastSecond = t.tm_sec;
            needRedraw = false;
        }

        Sleep(30); // 降低延迟，提高响应速度
    }

    EndBatchDraw();
    closegraph();
    return 0;
}
