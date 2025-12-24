#include <Windows.h>
#include <wchar.h>
#include <cstdlib>  // для генерации случайных чисел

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


LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInt, HINSTANCE hPrev, PWSTR pCmdLine, int nCmdShow) {
	// попытка извлечь аргумент для размера поля
	if (pCmdLine && wcslen(pCmdLine) > 0) {
		wchar_t* end;
		long val = wcstol(pCmdLine, &end, 10); // преобразование строки в число

		// проверяем, что вся строка является числом и оно положительное
		if (*end == L'\0' && val > 0) {
			N = static_cast<int>(val);
		}
		else {
			MessageBox(NULL, L"Введено некорректное значение для размера поля(Необходимо ввести одно целое число). Используется N = 3.",
				L"Ошибка ввода", MB_OK | MB_ICONWARNING);
		}
	}

	InitCellState();

	WNDCLASS SoftwareWindClass = { 0 }; // инициализируем класс окна
	SoftwareWindClass.hIcon = LoadIcon(NULL, IDI_APPLICATION); // устанавливаем иконку
	SoftwareWindClass.hCursor = LoadCursor(NULL, IDC_ARROW); // устанавливаем курсор
	SoftwareWindClass.hInstance = hInt; // указывает дескриптор текущего экземпляра приложения
	SoftwareWindClass.lpszClassName = L"MainWindowClass"; // имя класса окна, которое будет использоваться для последующего создания окна
	SoftwareWindClass.hbrBackground = CreateSolidBrush(RGB(0, 0, 255)); // цвет фона окна, задаём через кисть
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

	// очищаем память от двумерного массива состояний ячеек
	FreeCellState();
	// Очистка ресурсов перед выходом
	DestroyWindow(hwnd);
	UnregisterClass(L"MainWindowClass", hInt);

	return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {

	switch (uMsg) {
	case WM_SIZE: // Изменение размеров окна
		width = LOWORD(lParam);
		height = HIWORD(lParam);
		InvalidateRect(hwnd, NULL, TRUE);  // Перерисовываем окно
		return 0;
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
		// удаляем кисть для закраски фона
		if (hBackgroundBrush) {
			DeleteObject(hBackgroundBrush);
		}
		PostQuitMessage(0); // Закрываем окно
		return 0;
	}
	default:
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
}
