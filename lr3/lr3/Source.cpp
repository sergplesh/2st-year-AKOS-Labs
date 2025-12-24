#include <Windows.h>
#include <wchar.h>
#include <cstdlib>  // для генерации случайных чисел
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>

#define CONFIG_PATH L"C:\\Users\\Admin\\source\\repos\\lr3\\x64\\Debug\\config.ini"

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

/// <summary>
/// Смена цвета фона
/// </summary>
/// <param name="hwnd">окно для смены фона</param>
void ChangeBackgroundColor(HWND hwnd) {
	// Генерируем случайный цвет
	backgroundColor = RGB(rand() % 256, rand() % 256, rand() % 256);

	// Удаляем старую кисть, если она есть
	if (hBackgroundBrush) {
		DeleteObject(hBackgroundBrush);
	}

	// Создаём новую кисть с новым цветом
	hBackgroundBrush = CreateSolidBrush(backgroundColor);

	// Меняем кисть фона для класса окна
	SetClassLongPtr(hwnd, GCLP_HBRBACKGROUND, (LONG_PTR)hBackgroundBrush);

	// Принудительно перерисовываем окно
	InvalidateRect(hwnd, NULL, TRUE);
}

void UpdateGridColor(int delta, HWND hwnd) {
	colorStep += delta;
	if (colorStep < 0) colorStep = 0;
	if (colorStep > 255) colorStep = 255;
	gridColor = RGB(255 - colorStep, 0, colorStep); // Интерполяция между красным и синим
	InvalidateRect(hwnd, NULL, TRUE);
}

/// <summary>
/// Инициализация двумерного массива состояний ячеек
/// </summary>
void InitCellState() {
	cellState = new int* [N]; // Выделение памяти для массива указателей на строки игровой сетки
	for (int i = 0; i < N; i++) {
		cellState[i] = new int[N] { 0 };  // Заполняем нулями строки игровой сетки
	}
}
/// <summary>
/// Очищение двумерного массива из памяти
/// </summary>
void FreeCellState() {
	if (cellState) { // Проверяем, что указатель не нулевой
		for (int i = 0; i < N; i++) {
			if (cellState[i]) { // Проверяем, что указатель на строку не нулевой
				delete[] cellState[i];  // Освобождаем память для каждой строки
			}
		}
		delete[] cellState; // Освобождаем память для массива указателей
		cellState = nullptr; // Обнуляем указатель, чтобы избежать повторного освобождения
	}
}






























// Вместо форматированной строки создаём структуру и заполняем её
//struct ConfigData {
//	int N, width, height;
//	COLORREF backgroundColor;
//	COLORREF gridColor;
//} config;

// ПЕРВЫЕ МЕТОДЫ
void SaveConfigFirst() {
	// создание файла CONFIG_PATH
	HANDLE hFile = CreateFile(CONFIG_PATH, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	// если файл не открылся - ошибка
	if (hFile == INVALID_HANDLE_VALUE) {
		//std::wcerr << L"Ошибка при открытии файла для записи: " << GetLastError() << std::endl;
		wchar_t errorMessage[256];
		swprintf_s(errorMessage, L"Ошибка при открытии файла для записи: %d", GetLastError());
		MessageBoxW(NULL, errorMessage, L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	// Заполняем структуру
	//config.N = N;
	//config.width = width;
	//config.height = height;
	//config.backgroundColor = backgroundColor;
	//config.gridColor = gridColor;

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

	// Размер данных — просто sizeof(ConfigData), без строки и форматирования
	//DWORD fileSize = sizeof(ConfigData);
	
	// Размер в байтах
	DWORD fileSize = written * sizeof(wchar_t);

	// создает отображение файла в память с вычисленным размером
	HANDLE hMapping = CreateFileMapping(hFile, NULL, PAGE_READWRITE, 0, fileSize, NULL);
	// Создание не удалось - ошибка
	if (!hMapping) {
		//std::wcerr << L"Ошибка CreateFileMapping: " << GetLastError() << std::endl;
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
		//std::wcerr << L"Ошибка MapViewOfFile: " << GetLastError() << std::endl;
		wchar_t errorMessage[256];
		swprintf_s(errorMessage, L"Ошибка MapViewOfFile: %d", GetLastError());
		MessageBoxW(NULL, errorMessage, L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return;
	}

	// Записываем бинарную структуру напрямую
	//memcpy(pMapped, &config, fileSize);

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
		//std::wcerr << L"Ошибка при открытии файла для чтения: " << GetLastError() << std::endl;
		MessageBoxW(NULL, (L"Ошибка при открытии файла для чтения(Возможно конфигурационного файла пока не существует): " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	// получаем размер файла
	DWORD fileSize = GetFileSize(hFile, NULL);

	// Размер файла должен точно равняться размеру структуры
	/*if (fileSize != sizeof(ConfigData)) {
		MessageBoxW(NULL, L"Ошибка: неправильный формат конфигурационного файла", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}*/

	// если неправильный размер, файл пуст или поврежден - ошибка
	if (fileSize == INVALID_FILE_SIZE || fileSize == 0) {
		//std::wcerr << L"Файл пуст или ошибка получения размера файла" << std::endl;
		MessageBoxW(NULL, L"Файл пуст или ошибка получения размера файла", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// Проверяем, чтобы размер не превышал буфер
	if (fileSize >= sizeof(wchar_t) * 256) {
		//std::wcerr << L"Ошибка: файл слишком большой" << std::endl;
		MessageBoxW(NULL, L"Ошибка: файл слишком большой", L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// создаём отображение файла в память
	HANDLE hMapping = CreateFileMapping(hFile, NULL, PAGE_READONLY, 0, fileSize, NULL);
	if (!hMapping) {
		//std::wcerr << L"Ошибка CreateFileMapping: " << GetLastError() << std::endl;
		MessageBoxW(NULL, (L"Ошибка CreateFileMapping: " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hFile);
		return;
	}

	// загружаем данные в память
	LPCVOID pMapped = MapViewOfFile(hMapping, FILE_MAP_READ, 0, 0, fileSize);
	if (!pMapped) {
		//std::wcerr << L"Ошибка MapViewOfFile: " << GetLastError() << std::endl;
		MessageBoxW(NULL, (L"Ошибка MapViewOfFile: " + std::to_wstring(GetLastError())).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return;
	}

	// Прямо читаем бинарную структуру
	//ConfigData config;
	//memcpy(&config, pMapped, sizeof(ConfigData));

	// Назначаем значения
	//N = config.N;
	//width = config.width;
	//height = config.height;
	//backgroundColor = config.backgroundColor;
	//gridColor = config.gridColor;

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
		//std::wcerr << L"Ошибка при чтении конфигурации!" << std::endl;
		MessageBoxW(NULL, L"Ошибка при чтении конфигурации!", L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	backgroundColor = RGB(bgR, bgG, bgB); // цвет фона
	gridColor = RGB(gridR, gridG, gridB); // цвет сетки
}

// ВТОРЫЕ МЕТОДЫ
void SaveConfigSecond()
{
	FILE* file;
	errno_t err = fopen_s(&file, "config.ini", "w");

	//// Меняем режим на двоичный
	//errno_t err = fopen_s(&file, "config.bin", "wb");

	if (err != 0 || file == NULL) {
		MessageBoxW(NULL, L"Ошибка открытия файла для записи!", L"Ошибка", MB_OK | MB_ICONERROR);
		return;\
	}

	//config.N = N;
	//config.width = width;
	//config.height = height;
	//config.backgroundColor = backgroundColor;
	//config.gridColor = gridColor;

	char buffer[256]; // Буфер для формирования строки
	int len = snprintf(buffer, sizeof(buffer),
		"N=%d\n"
		"width=%d\n"
		"height=%d\n"
		"backgroundColor=%d %d %d\n"
		"gridColor=%d %d %d\n",
		N, width, height,
		GetRValue(backgroundColor), GetGValue(backgroundColor), GetBValue(backgroundColor),
		GetRValue(gridColor), GetGValue(gridColor), GetBValue(gridColor)
	);

	//// Записываем всю структуру в файл
	//fwrite(&config, sizeof(ConfigData), 1, file)
	
	// Записываем данные в файл
	fwrite(buffer, sizeof(char), len, file);
	fclose(file);
}

void LoadConfigSecond()
{
	FILE* file;
	errno_t err = fopen_s(&file, "config.ini", "r");
	if (err != 0 || file == NULL) {
		MessageBoxW(NULL, L"Файл конфигурации не найден, создаётся новый с настройками по умолчанию.", L"Предупреждение", MB_OK | MB_ICONWARNING);
		SaveConfigSecond(); // создаём файл с настройками по умолчанию
		return;
	}

	//// Меняем режим на двоичный
	//errno_t err = fopen_s(&file, "config.bin", "rb");

	//// Структура для чтения
	//ConfigData config;

	char buffer[512]; // Буфер для хранения содержимого файла
	size_t bytesRead = fread(buffer, sizeof(char), sizeof(buffer) - 1, file);
	buffer[bytesRead] = '\0'; // Добавляем нуль-терминатор в конец строки
	fclose(file);

	// Временные переменные для чтения
	int tempN = 3, tempWidth = 320, tempHeight = 240;
	int bgR = 0, bgG = 0, bgB = 255;
	int gridR = 255, gridG = 0, gridB = 0;

	//// Проверяем успешность чтения
	//if (fread(&config, sizeof(ConfigData), 1, file) != 1) {
	//	MessageBoxW(NULL, L"Ошибка чтения конфигурационного файла!", L"Ошибка", MB_OK | MB_ICONERROR);
	//	fclose(file);
	//	return;
	//}
	
	// Разбираем содержимое буфера
	sscanf_s(buffer,
		"N=%d\n"
		"width=%d\n"
		"height=%d\n"
		"backgroundColor=%d %d %d\n"
		"gridColor=%d %d %d\n",
		&tempN, &tempWidth, &tempHeight,
		&bgR, &bgG, &bgB,
		&gridR, &gridG, &gridB
	);

	// Применяем настройки
	N = tempN;
	width = tempWidth;
	height = tempHeight;
	backgroundColor = RGB(bgR, bgG, bgB);
	gridColor = RGB(gridR, gridG, gridB);

	//// Назначаем значения
	//N = config.N;
	//width = config.width;
	//height = config.height;
	//backgroundColor = config.backgroundColor;
	//gridColor = config.gridColor;
}

// ТРЕТИЕ МЕТОДЫ
void SaveConfigThird()
{
	std::wofstream file(CONFIG_PATH);
	if (!file)
	{
		//std::wcerr << L"Ошибка открытия файла для записи\n";
		MessageBoxW(NULL, L"Ошибка открытия файла для записи!", L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	// Запись данных в файл
	file << L"N = " << N << L"\n";
	file << L"width = " << width << L"\n";
	file << L"height = " << height << L"\n";

	file << L"backgroundColor = " << GetRValue(backgroundColor) << L" "
		<< GetGValue(backgroundColor) << L" "
		<< GetBValue(backgroundColor) << L"\n";

	file << L"gridColor = " << GetRValue(gridColor) << L" "
		<< GetGValue(gridColor) << L" "
		<< GetBValue(gridColor) << L"\n";

	file.close();
}

void LoadConfigThird()
{
	std::wifstream file(CONFIG_PATH);
	if (!file)
	{
		//std::wcerr << L"Ошибка открытия файла для чтения\n";
		MessageBoxW(NULL, L"Ошибка открытия файла для чтения! (Возможно конфигурационного файла пока не существует)", L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	std::wstring line;
	while (std::getline(file, line))
	{
		std::wistringstream iss(line);
		std::wstring key;
		wchar_t equalSign;

		if (!(iss >> key >> equalSign))
			continue; // Ошибка в формате строки

		if (key == L"N")
			iss >> N;
		else if (key == L"width")
			iss >> width;
		else if (key == L"height")
			iss >> height;
		else if (key == L"backgroundColor")
		{
			int r, g, b;
			if (iss >> r >> g >> b)
				backgroundColor = RGB(r, g, b);
		}
		else if (key == L"gridColor")
		{
			int r, g, b;
			if (iss >> r >> g >> b)
				gridColor = RGB(r, g, b);
		}
	}

	file.close();
}

// ЧЕТВЁРТЫЕ МЕТОДЫ
void SaveConfigFourth()
{
	HANDLE hFile = CreateFileW(CONFIG_PATH, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		//std::wcerr << L"Ошибка создания файла\n";
		MessageBoxW(NULL, L"Ошибка создания файла", L"Ошибка", MB_OK | MB_ICONERROR);
		return;
	}

	DWORD written;
	WCHAR buffer[256];

	swprintf_s(buffer, L"N=%d\n", N);
	WriteFile(hFile, buffer, (DWORD)wcslen(buffer) * sizeof(WCHAR), &written, NULL);

	swprintf_s(buffer, L"width=%d\n", width);
	WriteFile(hFile, buffer, (DWORD)wcslen(buffer) * sizeof(WCHAR), &written, NULL);

	swprintf_s(buffer, L"height=%d\n", height);
	WriteFile(hFile, buffer, (DWORD)wcslen(buffer) * sizeof(WCHAR), &written, NULL);

	swprintf_s(buffer, L"backgroundColor=%d %d %d\n", GetRValue(backgroundColor), GetGValue(backgroundColor), GetBValue(backgroundColor));
	WriteFile(hFile, buffer, (DWORD)wcslen(buffer) * sizeof(WCHAR), &written, NULL);

	swprintf_s(buffer, L"gridColor=%d %d %d\n", GetRValue(gridColor), GetGValue(gridColor), GetBValue(gridColor));
	WriteFile(hFile, buffer, (DWORD)wcslen(buffer) * sizeof(WCHAR), &written, NULL);

	CloseHandle(hFile);
}
void LoadConfigFourth()
{
	HANDLE hFile = CreateFileW(CONFIG_PATH, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		MessageBoxW(NULL, L"Файл конфигурации не найден, создаю новый с настройками по умолчанию...", L"Ошибка", MB_OK | MB_ICONERROR);
		SaveConfigFourth();
		return;
	}

	// Проверка, не пуст ли файл
	DWORD fileSize = GetFileSize(hFile, NULL);
	if (fileSize == INVALID_FILE_SIZE || fileSize == 0)
	{
		MessageBoxW(NULL, L"Файл конфигурации пуст. Устанавлены настройки по умолчанию.", L"Ошибка", MB_OK | MB_ICONERROR);
		SaveConfigFourth();
		CloseHandle(hFile);
		return;
	}

	WCHAR buffer[512] = { 0 };
	DWORD bytesRead;
	ReadFile(hFile, buffer, sizeof(buffer) - sizeof(WCHAR), &bytesRead, NULL);
	buffer[bytesRead / sizeof(WCHAR)] = L'\0';

	CloseHandle(hFile);

	// Временные переменные для проверки корректности
	int tempN = N, tempWidth = width, tempHeight = height;
	int r1 = 0, g1 = 0, b1 = 255;
	int r2 = 255, g2 = 0, b2 = 0;

	WCHAR* context;
	WCHAR* line = wcstok_s(buffer, L"\n", &context);
	while (line != NULL)
	{
		if (wcsncmp(line, L"N=", 2) == 0)
		{
			if (swscanf_s(line + 2, L"%d", &tempN) != 1 || tempN < 1 || tempN > 100)
			{
				MessageBoxW(NULL, L"Ошибка чтения N, оставляю значение по умолчанию", L"Ошибка", MB_OK | MB_ICONERROR);
				tempN = N;
			}
		}
		else if (wcsncmp(line, L"width=", 6) == 0)
		{
			if (swscanf_s(line + 6, L"%d", &tempWidth) != 1 || tempWidth < 100 || tempWidth > 1920)
			{
				MessageBoxW(NULL, L"Ошибка чтения width, оставляю значение по умолчанию", L"Ошибка", MB_OK | MB_ICONERROR);
				tempWidth = width;
			}
		}
		else if (wcsncmp(line, L"height=", 7) == 0)
		{
			if (swscanf_s(line + 7, L"%d", &tempHeight) != 1 || tempHeight < 100 || tempHeight > 1080)
			{
				MessageBoxW(NULL, L"Ошибка чтения height, оставляю значение по умолчанию", L"Ошибка", MB_OK | MB_ICONERROR);
				tempHeight = height;
			}
		}
		else if (wcsncmp(line, L"backgroundColor=", 16) == 0)
		{
			if (swscanf_s(line + 16, L"%d %d %d", &r1, &g1, &b1) != 3)
			{
				MessageBoxW(NULL, L"Ошибка чтения backgroundColor, оставляю белый цвет", L"Ошибка", MB_OK | MB_ICONERROR);
				r1 = 255; g1 = 255; b1 = 255;
			}
		}
		else if (wcsncmp(line, L"gridColor=", 10) == 0)
		{
			if (swscanf_s(line + 10, L"%d %d %d", &r2, &g2, &b2) != 3)
			{
				MessageBoxW(NULL, L"Ошибка чтения gridColor, оставляю красный цвет", L"Ошибка", MB_OK | MB_ICONERROR);
				r2 = 255; g2 = 0; b2 = 0;
			}
		}

		line = wcstok_s(NULL, L"\n", &context);
	}

	// Устанавливаем только если данные корректны
	N = tempN;
	width = tempWidth;
	height = tempHeight;
	backgroundColor = RGB(r1, g1, b1);
	gridColor = RGB(r2, g2, b2);
}
































LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInt, HINSTANCE hPrev, PWSTR pCmdLine, int nCmdShow) {

	int method = 1; // Метод чтения/записи по умолчанию
	int parsedN = 3; // Значение N по умолчанию

	// Разбираем командную строку
	if (pCmdLine && *pCmdLine) {
		wchar_t methodStr[10], nStr[10];
		if (swscanf_s(pCmdLine, L"%9s %9s", methodStr, (unsigned)_countof(methodStr), nStr, (unsigned)_countof(nStr)) == 2) {
			method = _wtoi(methodStr);
			parsedN = _wtoi(nStr);

			// Проверяем корректность введённых данных
			if (method < 1 || method > 4) {
				MessageBox(NULL, L"Ошибка: метод должен быть от 1 до 4.", L"Ошибка", MB_OK | MB_ICONERROR);
				return 1;
			}
			if (parsedN < 3) {
				MessageBox(NULL, L"Ошибка: N должно быть 3 или больше.", L"Ошибка", MB_OK | MB_ICONERROR);
				return 1;
			}
		}
		else {
			MessageBox(NULL, L"Ошибка: укажите метод (1-4) и N (>=3).", L"Ошибка", MB_OK | MB_ICONERROR);
			return 1;
		}
	}


	// Выбор метода сохранения/загрузки
	switch (method) {
	case 1:
		//SaveConfigFirst();
		LoadConfigFirst();
		break;
	case 2:
		//SaveConfigSecond();
		LoadConfigSecond();
		break;
	case 3:
		//SaveConfigThird();
		LoadConfigThird();
		break;
	case 4:
		//SaveConfigFourth();
		LoadConfigFourth();
		break;
	default:
		MessageBox(NULL, L"Ошибка: неизвестный метод.", L"Ошибка", MB_OK | MB_ICONERROR);
		return 1;
	}

	N = parsedN; // Устанавливаем новое N

	InitCellState();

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

	ShowWindow(hwnd, nCmdShow);

	MSG SoftwareMsg = { 0 }; // структура для хранения сообщений, поступающих в приложение
	while (GetMessage(&SoftwareMsg, NULL, NULL, NULL)) { // цикл обработки сообщений
		TranslateMessage(&SoftwareMsg); // переводим клавиатурные сообщения
		DispatchMessage(&SoftwareMsg); // отправляем извлеченное сообщение в соответствующую функцию обработки
	}

	// Выбор метода сохранения/загрузки
	switch (method) {
	case 1:
		SaveConfigFirst();
		//LoadConfigFirst();
		break;
	case 2:
		SaveConfigSecond();
		//LoadConfigSecond();
		break;
	case 3:
		SaveConfigThird();
		//LoadConfigThird();
		break;
	case 4:
		SaveConfigFourth();
		//LoadConfigFourth();
		break;
	default:
		MessageBox(NULL, L"Ошибка: неизвестный метод.", L"Ошибка", MB_OK | MB_ICONERROR);
		return 1;
	}

	// очищаем память от двумерного массива состояний ячеек
	FreeCellState();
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

		if (wParam == MK_LBUTTON) {
			cellState[row][col] = (cellState[row][col] == 1) ? 0 : 1;
		}
		else if (wParam == MK_RBUTTON) {
			cellState[row][col] = (cellState[row][col] == 2) ? 0 : 2;
		}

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