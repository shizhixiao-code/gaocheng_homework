#include <iostream>
#include <conio.h>
#include <Windows.h>
#include <iomanip>
using namespace std;

// 请尽量不要使用全局变量

void wait_for_enter();
void print_menu();
void print_help();
void print_exit();
void print_interface(int board[4][4], int score, int step);
void play_game();
void generate_new_number(int board[4][4]);
bool can_move(int board[4][4]);
bool process_row_left(int row[4], int& added_score);
bool move_left(int board[4][4], int& score);
bool move_right(int board[4][4], int& score);
bool move_up(int board[4][4], int& score);
bool move_down(int board[4][4], int& score);
void play_game()
{
	// 变量声明
	int board[4][4] = {}; // 4*4的棋盘
	int score = 0;        // 分数
	int step = 0;         // 步数
	bool win_shown = false; // 是否已弹出胜利提示
	srand(static_cast<unsigned int>(time(nullptr)));
	generate_new_number(board);
	generate_new_number(board);
	print_interface(board, score, step);

	while (1)
	{
		int input = _getch();
		bool moved = false;

		if (input == 27) // ESC键
		{
			break;
		}
		else if (input == 0xE0 || input == 0x00) // 方向键前缀
		{
			input = _getch(); // 获取实际方向键代码
			switch (input)
			{
			case 72: moved = move_up(board, score);    // 上
				break;
			case 80: moved = move_down(board, score);  // 下
				break;
			case 75: moved = move_left(board, score);  // 左
				break;
			case 77: moved = move_right(board, score); // 右
				break;
			}
		}

		if (moved)
		{
			step++;
			generate_new_number(board);
			print_interface(board, score, step);
		}

		// 只在第一次达成2048时弹出提示
		if (!win_shown) {
			for (int i = 0; i < 4; i++)
			{
				for (int j = 0; j < 4; j++)
				{
					if (board[i][j] == 2048)
					{
						cout << "恭喜达成2048！游戏胜利！" << endl;
						cout << "按回车键继续游戏，或按ESC键退出..." << endl;
						while (true) {
							int ch = _getch();
							if (ch == 27) // ESC
								return;
							if (ch == '\r') // 回车
								break;
						}
						win_shown = true;
						print_interface(board, score, step); // 重新显示界面
						break;
					}
				}
				if (win_shown) break;
			}
		}

		if (!can_move(board))
		{
			print_interface(board, score, step);
			cout << "游戏结束，无法继续移动！" << endl;
			wait_for_enter();
			break;
		}
	}
}

int main()
{
	char choice = '\0';
	// 设置控制台标题为2048
	SetConsoleTitle(TEXT("2048"));
	// 主循环
	while (1)
	{
		// 调用菜单显示函数
		print_menu();
		// 获取用户选择
		choice = _getche();

		// 根据用户选择进行相应操作
		switch (choice)
		{
		case 'a':
			play_game();
			break;
		case 'b':
			print_help();
			break;
		case 'c':
			print_exit();
			return 0;
		default:
			cout << "\n输入错误，请重新输入" << endl;
			wait_for_enter();
		}
	}
	return 0;
}

void wait_for_enter()
{
	cout << endl << "按回车键继续";
	while (_getch() != '\r')
		;
	cout << endl << endl;
}

void print_menu()
{
	// 清屏
	system("CLS");
	// 获取标准输出设备句柄
	HANDLE handle_out = GetStdHandle(STD_OUTPUT_HANDLE);
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN);
	// 打印菜单
	cout << "--------------------------------------------\n";
	cout << "********************************************\n";
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
	// 打印标题
	cout << "                   2048\n";
	cout << "                a.经典模式\n";
	cout << "                b.游戏规则\n";
	cout << "                c.退出游戏\n";
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN);
	// 打印菜单
	cout << "********************************************\n";
	cout << "--------------------------------------------\n";

	// 恢复控制台文字颜色为默认颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
	cout << "\n请输入你的选择(a-c):";
}

void print_help()
{
	// 清屏
	system("CLS");
	// 获取标准输出设备句柄
	HANDLE handle_out = GetStdHandle(STD_OUTPUT_HANDLE);
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN);
	cout << "--------------------------------------------\n";
	cout << "********************************************\n\n";
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
	// 打印游戏规则
	cout << "操作说明：\n\n";
	cout << "↓：下   ←：左  ↑：上  →：右  ESC键：退出\n\n";
	cout << "游戏介绍：\n\n";
	cout << "每次选择一个方向移动，移动时数字向该方向靠拢\n";
	cout << "相同数字可合并，移动后空格处会生成随机数字2/4\n";
	cout << "如果得到数字2048，则游戏胜利!\n";
	cout << "如果棋盘被数字填满，无法进行移动，则游戏失败!\n\n";
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_BLUE | FOREGROUND_GREEN);
	cout << "********************************************\n";
	cout << "--------------------------------------------\n";
	// 恢复控制台文字颜色为默认颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
	wait_for_enter();
}

void print_exit()
{
	cout << "\n退出中";
	for (int i = 4; i > 0; --i)
	{
		Sleep(200);
		cout << ".";
	}
}

void print_interface(int board[4][4], int score, int step)
{
	// 清屏
	system("CLS");
	//获取标准输入设备句柄
	HANDLE handle_out = GetStdHandle(STD_OUTPUT_HANDLE);
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN);
	// 打印游戏界面
	cout << "            --------------------------------------------\n";
	cout << "            分数：" << setw(6) << score << "              步数：" << setw(6) << step << endl;
	cout << "            --------------------------------------------\n";
	cout << "            ********************************************\n";
	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
	cout << "                       |----|----|----|----|\n";

	for (int i = 0; i < 4; i++)
	{
		cout << "                       |";
		for (int j = 0; j < 4; j++)
		{
			if (board[i][j] != 0)
			{
				cout << setw(4) << board[i][j] << "|";
			}
			else
			{
				cout << "    |";
			}
		}
		cout << "\n                       |----|----|----|----|\n";
	}

	// 设置控制台文字颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN);
	cout << "            ********************************************\n";
	cout << "            --------------------------------------------\n";
	cout << "            ↓：下   ←：左  ↑：上  →：右  ESC键：退出\n\n";

	// 恢复控制台文字颜色为默认颜色
	SetConsoleTextAttribute(handle_out, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
}
void generate_new_number(int board[4][4])
{
	int empty_cells[16][2];//存储空单元格的行列坐标
	int count = 0;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			if (board[i][j] == 0)
			{
				empty_cells[count][0] = i;
				empty_cells[count][1] = j;
				count++;
			}
		}
	}
	if (count > 0)
	{
		int idx = rand() % count;//使获得0到count-1之间的整数，可以做到随机选择单元格
		board[empty_cells[idx][0]][empty_cells[idx][1]] = (rand() % 10 == 0) ? 4 : 2;
	}
}
bool can_move(int board[4][4])
{
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			if (board[i][j] == 0)
				return true;
			if (i < 3 && board[i][j] == board[i + 1][j])
				return true;
			if (j < 3 && board[i][j] == board[i][j + 1])
				return true;
		}
	}
	return false;
}
bool process_row_left(int row[4], int& added_score) {
	int new_row[4] = { 0 };
	int pos = 0;
	added_score = 0;
	// 先处理非零数字
	for (int i = 0; i < 4; ++i) {
		if (row[i] != 0) {
			new_row[pos++] = row[i];
		}
	}

	// 合并相同数字
	for (int i = 0; i < 3; ++i) {
		if (new_row[i] != 0 && new_row[i] == new_row[i + 1]) {
			new_row[i] *= 2;
			added_score += new_row[i];
			// 移动剩余元素
			for (int j = i + 1; j < 3; ++j) {
				new_row[j] = new_row[j + 1];
			}
			new_row[3] = 0;
		}
	}

	// 检查是否有变化
	bool changed = false;
	for (int i = 0; i < 4; ++i) {
		if (row[i] != new_row[i]) {
			row[i] = new_row[i];
			changed = true;
		}
	}
	return changed;
}
bool move_left(int board[4][4], int& score) {
	int total_added = 0;
	bool moved = false;
	for (int i = 0; i < 4; ++i) {
		int row[4] = { board[i][0], board[i][1], board[i][2], board[i][3] };
		int added = 0;
		if (process_row_left(row, added)) {
			moved = true;
			total_added += added;
			for (int j = 0; j < 4; ++j) board[i][j] = row[j];
		}
	}
	score += total_added;
	return moved;
}

bool move_right(int board[4][4], int& score) {
	int total_added = 0;
	bool moved = false;
	for (int i = 0; i < 4; ++i) {
		int row[4] = { board[i][3], board[i][2], board[i][1], board[i][0] };
		int added = 0;
		if (process_row_left(row, added)) {
			moved = true;
			total_added += added;
			for (int j = 0; j < 4; ++j) board[i][3 - j] = row[j];
		}
	}
	score += total_added;
	return moved;
}

bool move_up(int board[4][4], int& score) {
	int total_added = 0;
	bool moved = false;
	for (int j = 0; j < 4; ++j) {
		int col[4] = { board[0][j], board[1][j], board[2][j], board[3][j] };
		int added = 0;
		if (process_row_left(col, added)) {
			moved = true;
			total_added += added;
			for (int i = 0; i < 4; ++i) board[i][j] = col[i];
		}
	}
	score += total_added;
	return moved;
}

bool move_down(int board[4][4], int& score) {
	int total_added = 0;
	bool moved = false;
	for (int j = 0; j < 4; ++j) {
		int col[4] = { board[3][j], board[2][j], board[1][j], board[0][j] };
		int added = 0;
		if (process_row_left(col, added)) {
			moved = true;
			total_added += added;
			for (int i = 0; i < 4; ++i) board[3 - i][j] = col[i];
		}
	}
	score += total_added;
	return moved;
}