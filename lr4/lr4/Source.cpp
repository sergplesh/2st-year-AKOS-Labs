#include <Windows.h>
#include <wchar.h>
#include <cstdlib>  // для генерации случайных чисел
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <memoryapi.h> // Для работы с разделяемой памятью

struct SharedData {
	int N; // размер поля
	int cellStates[30][30]; // Максимальный размер поля 30*30
	COLORREF backgroundColor;
	COLORREF gridColor;
	int colorStep;
};

// Глобальные переменные для межпроцессного взаимодействия
HANDLE hSharedMemory = NULL;
LPVOID pSharedMemory = NULL;
UINT WM_GAME_UPDATE = 0; // Идентификатор сообщения

#define CONFIG_PATH L"C:\\Users\\Admin\\source\\repos\\lr4\\x64\\Debug\\config.ini"

// ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
int N = 3;  // Количество ячеек (по умолчанию 3)
int** cellState;  // массив состояний клеток (0 - пустая, 1 - круг, 2 - крест)
int width = 320, height = 240; // ширина и высота окна (по умолчанию 320*240)
COLORREF backgroundColor = RGB(0, 0, 255); // начальный цвет фона
HBRUSH hBackgroundBrush = NULL; // кисть для закраски фона
COLORREF gridColor = RGB(255, 0, 0); // цвет сетки (изначально красный цвет)
int colorStep = 0; // шаг для плавной смены цвета игровой сетки

/// <summary>
/// Рисование сетки для игры
/// </summary>
/// <param name="hdc">контекст рисования</param>
/// <param name="width">ширина окна</param>
/// <param name="height">высота окна</param>
void DrawGrid(HDC hdc, int width, int height) {
	// Исходя от размеров окна и количества ячеек N,
	int cellWidth = width / N; // вычисляем ширину ячейки сетки
	int cellHeight = height / N; // вычисляем высоту ячейки сетки

	// Чёрная обводка (толще)
	HPEN hPenBorder = CreatePen(PS_SOLID, 4, RGB(0, 0, 0)); // чёрное перо сплошной линией толщины 4 для рисования обводки
	HPEN hOldPen = (HPEN)SelectObject(hdc, hPenBorder); // Устанавливаем его в контекст рисования

	// Рисуем вертикальные и горизонтальные линии, создавая обводку для игровой сетки (количество линий сетки = N-1)
	for (int i = 1; i < N; i++) {
		MoveToEx(hdc, i * cellWidth, 0, NULL); // устанавливаем начало для рисования очередной вертикальной линии
		LineTo(hdc, i * cellWidth, height); // рисуем вертикальную линию
		MoveToEx(hdc, 0, i * cellHeight, NULL); // устанавливаем начало для рисования очередной горизонтальной линии
		LineTo(hdc, width, i * cellHeight); // рисуем горизонтальную линию
	}

	// Удаляем созданное нами перо
	SelectObject(hdc, hOldPen);
	DeleteObject(hPenBorder);

	// Линии сетки, рисуем поверх обводки
	HPEN hPenGrid = CreatePen(PS_SOLID, 2, gridColor); // перо сплошной линией толщины 2 для рисования сетки текущего цвета
	hOldPen = (HPEN)SelectObject(hdc, hPenGrid); // Устанавливаем его в контекст рисования

	// Рисуем вертикальные и горизонтальные линии, создавая игровую сетку (количество линий сетки = N-1)
	for (int i = 1; i < N; i++) {
		MoveToEx(hdc, i * cellWidth, 0, NULL); // устанавливаем начало для рисования очередной вертикальной линии
		LineTo(hdc, i * cellWidth, height); // рисуем вертикальную линию
		MoveToEx(hdc, 0, i * cellHeight, NULL); // устанавливаем начало для рисования очередной горизонтальной линии
		LineTo(hdc, width, i * cellHeight); // рисуем горизонтальную линию
	}

	// Удаляем созданное нами перо
	SelectObject(hdc, hOldPen);
	DeleteObject(hPenGrid);
}

/// <summary>
/// Отрисовываем уже поставленные крестики-нолики
/// </summary>
/// <param name="hdc">контекст рисования</param>
/// <param name="width">ширина окна</param>
/// <param name="height">высота окна</param>
void DrawShapes(HDC hdc, int width, int height) {
	// Исходя от размеров окна и количества ячеек N,
	int cellWidth = width / N; // вычисляем ширину ячейки сетки
	int cellHeight = height / N; // вычисляем высоту ячейки сетки

	// проходимся по двумерному массиву состояний ячеек
	for (int row = 0; row < N; row++) { // идём по строкам
		for (int col = 0; col < N; col++) { // идём пос толбцам
			// находим координаты верхнего левого угла текущей ячейки
			int x = col * cellWidth; // находим координату x
			int y = row * cellHeight; // находим координату y
			// находим координаты центра текущей ячейки
			int cx = x + cellWidth / 2; // находим центр ячейки по x
			int cy = y + cellHeight / 2; // находим центр ячейки по y
			// вычисляем радиус так, чтобы не круг не выходил за сетку
			int radius = min(cellWidth, cellHeight) / 3;

			if (cellState[row][col] == 1) { // Круг
				HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 0)); // Желтая кисть для закраски круга
				HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush); // устанавливаем в контекст рисования
				Ellipse(hdc, cx - radius, cy - radius, cx + radius, cy + radius); // рисуем круг с вычисленными координатами
				// Удаляем созданную нами кисть 
				SelectObject(hdc, hOldBrush);
				DeleteObject(hBrush);

				HPEN hPen = CreatePen(PS_SOLID, 5, RGB(0, 0, 0)); // Черный контур толщины 5
				HPEN hOldPen = (HPEN)SelectObject(hdc, hPen); // устанавливаем в контекст рисования
				Arc(hdc, cx - radius, cy - radius, cx + radius, cy + radius, 0, 0, 0, 0); // рисуем обводку с помощью дуги
				// Удаляем созданную нами кисть
				SelectObject(hdc, hOldPen);
				DeleteObject(hPen);
			}
			else if (cellState[row][col] == 2) { // Крестик
				int crossSize = min(cellWidth, cellHeight) / 2; // размер креста, вычисляем так, чтобы не выходил за рамки ячейки
				// рисуем крест в центре ячейки с вычисленным размером
				int halfSize = crossSize / 2; // вычисляем для пропорционального рисования креста

				// 1. Чёрный контур (рисуем чуть толще)
				HPEN hPenBorder = CreatePen(PS_SOLID, 10, RGB(0, 0, 0)); // черное перо толщины 10 сплошной линией
				HPEN hOldPen = (HPEN)SelectObject(hdc, hPenBorder); // устанавливаем в контекст рисования
				// рисуем две линии, исходя из вычисленных координат и размеров
				MoveToEx(hdc, cx - halfSize, cy - halfSize, NULL);
				LineTo(hdc, cx + halfSize, cy + halfSize);
				MoveToEx(hdc, cx + halfSize, cy - halfSize, NULL);
				LineTo(hdc, cx - halfSize, cy + halfSize);
				// Удаляем созданное нами перо
				SelectObject(hdc, hOldPen);
				DeleteObject(hPenBorder);

				// 2. Жёлтый крест (поверх контура)
				HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 0)); // желтое перо толщины 2 сплошной линией
				HPEN hOldPen2 = (HPEN)SelectObject(hdc, hPen); // устанавливаем в контекст рисования
				// рисуем две линии, исходя из вычисленных координат и размеров
				MoveToEx(hdc, cx - halfSize, cy - halfSize, NULL);
				LineTo(hdc, cx + halfSize, cy + halfSize);
				MoveToEx(hdc, cx + halfSize, cy - halfSize, NULL);
				LineTo(hdc, cx - halfSize, cy + halfSize);
				// Удаляем созданное нами перо
				SelectObject(hdc, hOldPen2);
				DeleteObject(hPen);
			}
		}
	}
}
void ChangeBackgroundColor(HWND hwnd) {
	SharedData* shared = (SharedData*)pSharedMemory;
	shared->backgroundColor = RGB(rand() % 256, rand() % 256, rand() % 256);
	backgroundColor = shared->backgroundColor;

	// Обновляем кисть
	if (hBackgroundBrush) {
		DeleteObject(hBackgroundBrush);
	}
	hBackgroundBrush = CreateSolidBrush(backgroundColor);
	SetClassLongPtr(hwnd, GCLP_HBRBACKGROUND, (LONG_PTR)hBackgroundBrush);

	// Уведомляем все окна
	PostMessage(HWND_BROADCAST, WM_GAME_UPDATE, 0, 0);
	InvalidateRect(hwnd, NULL, TRUE);
}

void UpdateGridColor(int delta, HWND hwnd) {
	SharedData* shared = (SharedData*)pSharedMemory;
	shared->colorStep += delta;
	if (shared->colorStep < 0) shared->colorStep = 0;
	if (shared->colorStep > 255) shared->colorStep = 255;

	shared->gridColor = RGB(255 - shared->colorStep, 0, shared->colorStep);
	gridColor = shared->gridColor;
	colorStep = shared->colorStep;

	PostMessage(HWND_BROADCAST, WM_GAME_UPDATE, 0, 0);
	InvalidateRect(hwnd, NULL, TRUE);
}

// ПЕРВЫЕ МЕТОДЫ
void SaveConfigFirst() {
	// создание файла CONFIG_PATH
	HANDLE hFile = CreateFile(CONFIG_PATH, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	// если файл не открылся - ошибка
	if (hFile == INVALID_HANDLE_VALUE) {
		wchar_t errorMessage[256];
		swprintf_s(errorMessage, L"Ошибка при открытии файла для записи: %d", GetLastError());
		MessageBoxW(NULL, errorMessage, L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}
	// Буфер для хранения текста конфигурации
	wchar_t buffer[256];

	// Формируем строку без лишнего места (записываем в него параметры N, width, height, цвет фона и сетки)
	int written = swprintf_s(buffer, L"N=%d\nwidth=%d\nheight=%d\nbackgroundColor=%d %d %d\ngridColor=%d %d %d\n",
		N, width, height, GetRValue(backgroundColor), GetGValue(backgroundColor), GetBValue(backgroundColor),
		GetRValue(gridColor), GetGValue(gridColor), GetBValue(gridColor));

	// Если форматирование не удалось - ошибка
	if (written < 0) {
		/*std::wcerr << L"Ошибка при форматировании строки" << std::endl;*/
		MessageBoxW(NULL, L"Ошибка при форматировании строки", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}
	// Размер в байтах
	DWORD fileSize = written * sizeof(wchar_t);

	// создает отображение файла в память с вычисленным размером
	HANDLE hMapping = CreateFileMapping(hFile, NULL, PAGE_READWRITE, 0, fileSize, NULL);
	// Создание не удалось - ошибка
	if (!hMapping) {
		wchar_t errorMessage[256];
		swprintf_s(errorMessage, L"Ошибка CreateFileMapping: %d", GetLastError());
		MessageBoxW(NULL, errorMessage, L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// получает указатель на участок памяти, соответствующий файлу
	LPVOID pMapped = MapViewOfFile(hMapping, FILE_MAP_WRITE, 0, 0, fileSize);
	// отображение не удалось - ошибка, обработчики закрываются
	if (!pMapped) {
		wchar_t errorMessage[256];
		swprintf_s(errorMessage, L"Ошибка MapViewOfFile: %d", GetLastError());
		MessageBoxW(NULL, errorMessage, L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return;
	}
	// Записываем данные (копирует строку конфигурации buffer в отображенный участок памяти pMapped)
	memcpy(pMapped, buffer, fileSize);

	// освобождаем память
	UnmapViewOfFile(pMapped);
	// закрываем отображение файла
	CloseHandle(hMapping);

	// обрезаем файл точно по записанному размеру
	SetFilePointer(hFile, fileSize, NULL, FILE_BEGIN);
	SetEndOfFile(hFile);

	// закрываем файл
	CloseHandle(hFile);
}
void LoadConfigFirst() {
	// открывает конфигурационный файл только для чтения (файл должен существовать)
	HANDLE hFile = CreateFile(CONFIG_PATH, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	// не удалось открыть файл - ошибка
	if (hFile == INVALID_HANDLE_VALUE) {
		MessageBoxW(NULL, (L"Ошибка при открытии файла для чтения(Возможно конфигурационного файла пока не существует): " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	// получаем размер файла
	DWORD fileSize = GetFileSize(hFile, NULL);

	// если неправильный размер, файл пуст или поврежден - ошибка
	if (fileSize == INVALID_FILE_SIZE || fileSize == 0) {
		MessageBoxW(NULL, L"Файл пуст или ошибка получения размера файла", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// Проверяем, чтобы размер не превышал буфер
	if (fileSize >= sizeof(wchar_t) * 256) {
		MessageBoxW(NULL, L"Ошибка: файл слишком большой", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// создаём отображение файла в память
	HANDLE hMapping = CreateFileMapping(hFile, NULL, PAGE_READONLY, 0, fileSize, NULL);
	if (!hMapping) {
		MessageBoxW(NULL, (L"Ошибка CreateFileMapping: " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// загружаем данные в память
	LPCVOID pMapped = MapViewOfFile(hMapping, FILE_MAP_READ, 0, 0, fileSize);
	if (!pMapped) {
		MessageBoxW(NULL, (L"Ошибка MapViewOfFile: " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return;
	}

	// копируем данные в буфер для чтения
	wchar_t buffer[256];
	memcpy(buffer, pMapped, fileSize);
	buffer[fileSize / sizeof(wchar_t)] = L'\0'; // Гарантированное завершение

	// Освобождаем ресурсы
	UnmapViewOfFile(pMapped);
	CloseHandle(hMapping);
	CloseHandle(hFile);

	// Читаем данные
	int bgR, bgG, bgB, gridR, gridG, gridB;
	if (swscanf_s(buffer, L"N=%d\nwidth=%d\nheight=%d\nbackgroundColor=%d %d %d\ngridColor=%d %d %d\n",
		&N, &width, &height, &bgR, &bgG, &bgB, &gridR, &gridG, &gridB) != 9)
	{
		MessageBoxW(NULL, L"Ошибка при чтении конфигурации!", L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	backgroundColor = RGB(bgR, bgG, bgB); // цвет фона
	gridColor = RGB(gridR, gridG, gridB); // цвет сетки
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInt, HINSTANCE hPrev, PWSTR pCmdLine, int nCmdShow) {

	HANDLE hTestSharedMem = OpenFileMapping(FILE_MAP_READ, FALSE, L"Local\\TicTacToeSharedMemory");
	bool isFirstInstance = (hTestSharedMem == NULL);

	if (hTestSharedMem) {
		CloseHandle(hTestSharedMem);
	}

	int parsedN = 3; // Значение N по умолчанию

	// Разбираем командную строку только если это первый экземпляр
	if (isFirstInstance && pCmdLine && *pCmdLine) {
		// Пропускаем пробелы в начале строки
		while (*pCmdLine == L' ') {
			pCmdLine++;
		}

		// Проверяем, что в строке только число
		wchar_t* endPtr;
		parsedN = wcstol(pCmdLine, &endPtr, 10);

		// Проверяем валидность ввода
		if (endPtr == pCmdLine || *endPtr != L'\0') {
			MessageBox(NULL, L"Ошибка: N должно быть целым числом от 3 до 30 (без других символов).",
				L"Ошибка", MB_OK | MB_ICONERROR);
			return 1;
		}

		if (parsedN < 3 || parsedN > 30) {
			MessageBox(NULL, L"Ошибка: N должно быть целым числом от 3 до 30.",
				L"Ошибка", MB_OK | MB_ICONERROR);
			return 1;
		}
	}
	else if (isFirstInstance && (!pCmdLine || !*pCmdLine)) {
		// Если это первый экземпляр и нет аргументов командной строки
		MessageBox(NULL, L"Используется значение по умолчанию N=3.",
			L"Информация", MB_OK | MB_ICONINFORMATION);
	}

	// Загружаем конфиг
	LoadConfigFirst();

	// Создаем или открываем разделяемую память
	hSharedMemory = CreateFileMapping(
		INVALID_HANDLE_VALUE,
		NULL,
		PAGE_READWRITE,
		0,
		sizeof(SharedData),
		L"Local\\TicTacToeSharedMemory"
	);

	if (hSharedMemory == NULL) {
		MessageBox(NULL, L"Не удалось создать разделяемую память", L"Ошибка", MB_OK | MB_ICONERROR);
		return 1;
	}

	pSharedMemory = MapViewOfFile(hSharedMemory, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedData));
	if (pSharedMemory == NULL) {
		MessageBox(NULL, L"Не удалось отобразить разделяемую память", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hSharedMemory);
		return 1;
	}

	SharedData* shared = (SharedData*)pSharedMemory;

	if (isFirstInstance) {
		memset(shared, 0, sizeof(SharedData));
		shared->N = parsedN; // Сохраняем N
		shared->backgroundColor = backgroundColor;
		shared->gridColor = gridColor;
		shared->colorStep = colorStep;
		N = parsedN;
	}
	else {
		N = shared->N; // Берем N из разделяемой памяти
		backgroundColor = shared->backgroundColor;
		gridColor = shared->gridColor;
		colorStep = shared->colorStep;

		MessageBox(NULL,
			L"Приложение уже запущено. Параметр N будет взят из существующего экземпляра.",
			L"Информация",
			MB_OK | MB_ICONINFORMATION);
	}

	WNDCLASS SoftwareWindClass = { 0 }; // инициализируем класс окна
	SoftwareWindClass.hIcon = LoadIcon(NULL, IDI_APPLICATION); // устанавливаем иконку
	SoftwareWindClass.hCursor = LoadCursor(NULL, IDC_ARROW); // устанавливаем курсор
	SoftwareWindClass.hInstance = hInt; // указывает дескриптор текущего экземпляра приложения
	SoftwareWindClass.lpszClassName = L"MainWindowClass"; // имя класса окна, которое будет использоваться для последующего создания окна
	SoftwareWindClass.hbrBackground = CreateSolidBrush(backgroundColor); // цвет фона окна, задаём через кисть
	SoftwareWindClass.lpfnWndProc = WindowProc; // указываем функцию для обработки сообщений

	// регистрируем созданный класс окна в системе (если регистрация не удалась, программа завершится с ошибкой)
	if (!RegisterClassW(&SoftwareWindClass)) {
		return -1;
	}

	// создаём окно
	HWND hwnd = CreateWindowW(
		L"MainWindowClass", // имя класса окна
		L"Игра крестики-нолики", // заголовок окна
		WS_OVERLAPPEDWINDOW | WS_VISIBLE, // комбинированный стиль для обычного окна с рамкой и кнопками, окно будет отображаться сразу
		200, 200, //координаты появления 
		width, height, //размер окна 
		NULL,
		NULL,
		NULL,
		NULL
	);

	// Регистрируем пользовательское сообщение
	WM_GAME_UPDATE = RegisterWindowMessage(L"WM_GAME_UPDATE_TICTACTOE");

	// Инициализация cellState
	cellState = (int**)malloc(N * sizeof(int*));
	for (int i = 0; i < N; i++) {
		cellState[i] = &shared->cellStates[i][0];
	}

	ShowWindow(hwnd, nCmdShow);

	MSG SoftwareMsg = { 0 }; // структура для хранения сообщений, поступающих в приложение
	while (GetMessage(&SoftwareMsg, NULL, NULL, NULL)) { // цикл обработки сообщений
		TranslateMessage(&SoftwareMsg); // переводим клавиатурные сообщения
		DispatchMessage(&SoftwareMsg); // отправляем извлеченное сообщение в соответствующую функцию обработки
	}

	SaveConfigFirst();

	// Освобождаем ресурсы межпроцессного взаимодействия
	if (pSharedMemory) {
		UnmapViewOfFile(pSharedMemory);
	}
	if (hSharedMemory) {
		CloseHandle(hSharedMemory);
	}

	if (cellState) {
		free(cellState);
	}

	// Очистка ресурсов перед выходом
	DestroyWindow(hwnd);
	UnregisterClass(L"MainWindowClass", hInt);
	// удаляем кисть для закраски фона
	if (hBackgroundBrush) {
		DeleteObject(hBackgroundBrush);
	}

	return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (uMsg == WM_GAME_UPDATE) {
		SharedData* shared = (SharedData*)pSharedMemory;

		// Синхронизируем цвета
		if (backgroundColor != shared->backgroundColor) {
			backgroundColor = shared->backgroundColor;
			if (hBackgroundBrush) {
				DeleteObject(hBackgroundBrush);
			}
			hBackgroundBrush = CreateSolidBrush(backgroundColor);
			SetClassLongPtr(hwnd, GCLP_HBRBACKGROUND, (LONG_PTR)hBackgroundBrush);
		}

		if (gridColor != shared->gridColor) {
			gridColor = shared->gridColor;
			colorStep = shared->colorStep;
		}

		InvalidateRect(hwnd, NULL, TRUE);
		return 0;
	}
	switch (uMsg) {
	case WM_SIZE: // Изменение размеров окна
	{
		width = LOWORD(lParam);
		height = HIWORD(lParam);
		InvalidateRect(hwnd, NULL, TRUE);  // Перерисовываем окно
		return 0;
	}
	case WM_PAINT: // Перерисовка окна
	{
		PAINTSTRUCT ps; // структура для хранения информации о рисовании
		HDC hdc = BeginPaint(hwnd, &ps); // создаём контекст рисования

		DrawGrid(hdc, width, height); // рисуем сетку для игры
		DrawShapes(hdc, width, height); // отрисовываем поставленные крестики-нолики в соответствующих ячейках

		EndPaint(hwnd, &ps); // завершаем и сообщаем о завершении рисования
		return 0;
	}
	case WM_LBUTTONDOWN: // Нажатие на левую кнопку мыши
	case WM_RBUTTONDOWN: // Нажатие на правую кнопку мыши
	{
		int x = LOWORD(lParam);
		int y = HIWORD(lParam);
		int cellWidth = width / N;
		int cellHeight = height / N;
		int row = y / cellHeight;
		int col = x / cellWidth;

		if (row >= N || col >= N) return 0;

		if (uMsg == WM_LBUTTONDOWN) {
			cellState[row][col] = (cellState[row][col] == 1) ? 0 : 1;
		}
		else if (uMsg == WM_RBUTTONDOWN) {
			cellState[row][col] = (cellState[row][col] == 2) ? 0 : 2;
		}

		// Уведомляем все окна об изменении
		PostMessage(HWND_BROADCAST, WM_GAME_UPDATE, 0, 0);

		// перерисовываем
		InvalidateRect(hwnd, NULL, TRUE);
		return 0;
	}
	case WM_MOUSEWHEEL: {
		int delta = GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? 5 : -5;
		UpdateGridColor(delta, hwnd);
		InvalidateRect(hwnd, NULL, TRUE);
		break;
	}
	case WM_KEYDOWN: // Обрабатываем нажатия различных клавиш
	{
		if (wParam == VK_ESCAPE) { // при нажатии на Esc
			PostQuitMessage(0); // Закрываем окно
		}
		else if (wParam == 'Q' && GetAsyncKeyState(VK_CONTROL) < 0) {
			PostQuitMessage(0);  // Закрываем при Ctrl+Q
		}
		else if (wParam == VK_RETURN) { // при нажатии на Enter
			ChangeBackgroundColor(hwnd); // Меняем фон
		}
		else if (wParam == 'C' && GetAsyncKeyState(VK_SHIFT) < 0) {
			ShellExecute(0, L"open", L"notepad.exe", NULL, NULL, SW_SHOWNORMAL); // Запуск Блокнота при Shift + C
		}
		return 0;
	}
	case WM_DESTROY:
	{
		// перед закрытием запоминаем размеры всего окна, а не только клиентской его части
		RECT rect;
		GetWindowRect(hwnd, &rect);
		width = rect.right - rect.left;
		height = rect.bottom - rect.top;

		PostQuitMessage(0); // Закрываем окно
		return 0;
	}
	default:
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
}
