#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define N_MAX 100   /* макс. число строк в таблице */
#define WIDTH 60    /* ширина графика в символах */
#define EPS   1e-9
#define LIM   1e8   /* предел аргумента sin: дальше теряется точность */
#define OK(v) (!isnan(v))   /* значение посчитано (не NAN) */

/* функция принимает x и возвращает значение; вне ОДЗ возвращает NAN */
typedef double (*TFun)(double x);

/* прототипы */
double func_y(double x);
double func_v(double x);
int func_tabl(TFun f, double xn, double xk, double h, int type,
	double* px, double* pres, int* ptrunc);
void func_set(TFun f, double* px, int n, double* pres);
int func_minmax(double* pres, int n, double* pmin, double* pmax);
int func_col(double y, double ymin, double ymax);
double func_rand(double xmin, double xmax);
void func_print(double* px, double* pres, int n, int sci);
double get_d(const char* msg);
int get_i(const char* msg, int lo, int hi);

/* Y(x) = sin(x^2 + 1/x + x^(1/3)) / tg(e^(cos(sqrt(x)))) * 10^-6
   ОДЗ: x > 0 (sqrt, 1/x, x^(1/3)); tg(t) не определён при cos(t) = 0.
   Точность: x < 1e-6 даёт 1/x > 1e6, а аргумент sin > 1e8 съедает
   около 8 из 16 верных цифр double - такие x считаем вне ОДЗ */
double func_y(double x) {
	double t, arg;
	if (x < 1e-6)
		return NAN;
	arg = x * x + 1.0 / x + pow(x, 1.0 / 3.0);
	if (arg > LIM)
		return NAN;
	t = exp(cos(sqrt(x)));
	if (fabs(cos(t)) < EPS)
		return NAN;
	return sin(arg) / tan(t) * 1e-6;
}

/* V(x) = sin(2.3x - 1)    при x > 2.5
		  1 - 3 ln|1 - x|  при 0 <= x <= 2.5   (x = 1 - вне ОДЗ, ln 0)
		  2 - x            при x < 0 */
double func_v(double x) {
	if (x > 2.5) {
		if (2.3 * x - 1 > LIM)
			return NAN;
		return sin(2.3 * x - 1);
	}
	if (x >= 0) {
		if (fabs(1 - x) < EPS)
			return NAN;
		return 1 - 3 * log(fabs(1 - x));
	}
	return 2 - x;
}

/* табуляция: type 1 - (xn,xk), 2 - [xn,xk), 3 - (xn,xk], 4 - [xn,xk]
   возвращает число точек (0 - неверные данные);
   *ptrunc = 1, если точек больше N_MAX и таблица обрезана */
int func_tabl(TFun f, double xn, double xk, double h, int type,
	double* px, double* pres, int* ptrunc) {
	int n = 0, i;
	double x, tol;
	*ptrunc = 0;
	if (h <= 0 || xn >= xk || type < 1 || type > 4)
		return 0;
	tol = h * 1e-9;
	i = (type == 1 || type == 3) ? 1 : 0;   /* исключаем левый конец */
	for (;; i++) {
		x = xn + i * h;                      /* без накопления ошибки */
		if (type == 1 || type == 2) {
			if (x >= xk - tol) break;        /* правый конец исключён */
		}
		else {
			if (x > xk + tol) break;         /* правый конец включён */
		}
		if (n >= N_MAX) {
			*ptrunc = 1;
			break;
		}
		px[n] = x;
		pres[n] = f(x);
		n++;
	}
	return n;
}

/* значения функции для готового набора x */
void func_set(TFun f, double* px, int n, double* pres) {
	int i;
	for (i = 0; i < n; i++)
		pres[i] = f(px[i]);
}

/* min и max среди посчитанных значений, возвращает их количество */
int func_minmax(double* pres, int n, double* pmin, double* pmax) {
	int i, k = 0;
	for (i = 0; i < n; i++) {
		if (!OK(pres[i])) continue;
		if (k == 0) {
			*pmin = pres[i];
			*pmax = pres[i];
		}
		else {
			if (pres[i] < *pmin) *pmin = pres[i];
			if (pres[i] > *pmax) *pmax = pres[i];
		}
		k++;
	}
	return k;
}

/* номер столбца для звёздочки */
int func_col(double y, double ymin, double ymax) {
	if (ymax - ymin < 1e-300)
		return 0;
	return (int)((y - ymin) / (ymax - ymin) * (WIDTH - 1));
}

/* случайное x строго внутри (xmin, xmax) */
double func_rand(double xmin, double xmax) {
	return xmin + (xmax - xmin) * ((rand() + 1.0) / (RAND_MAX + 2.0));
}

/* вывод таблицы; sci = 1 - значения в экспоненциальном виде (для Y) */
void func_print(double* px, double* pres, int n, int sci) {
	int i;
	printf(" |    x     |     f(x)     | \n");
	for (i = 0; i < n; i++) {
		if (!OK(pres[i]))
			printf(" | %8.3lf | %12s | \n", px[i], "вне ОДЗ");
		else if (sci)
			printf(" | %8.3lf | %12.4e | \n", px[i], pres[i]);
		else
			printf(" | %8.3lf | %12.4lf | \n", px[i], pres[i]);
	}
}

/* ввод вещественного числа с повтором при ошибке */
double get_d(const char* msg) {
	double v;
	int r, c;
	for (;;) {
		printf("%s", msg);
		r = scanf("%lf", &v);
		if (r == EOF) exit(0);
		while ((c = getchar()) != '\n' && c != EOF);   /* сброс строки */
		if (r == 1 && isfinite(v)) return v;
		printf("Ошибка: нужно ввести число\n");
	}
}

/* ввод целого из диапазона [lo, hi] с повтором при ошибке */
int get_i(const char* msg, int lo, int hi) {
	int v, r, c;
	for (;;) {
		printf("%s", msg);
		r = scanf("%d", &v);
		if (r == EOF) exit(0);
		while ((c = getchar()) != '\n' && c != EOF);
		if (r == 1 && v >= lo && v <= hi) return v;
		printf("Ошибка: нужно целое от %d до %d\n", lo, hi);
	}
}

int main(void) {
	double x, res;
	double xn, xk, h;
	int type, trunc;
	double mas_x[N_MAX];
	double mas_res[N_MAX];
	int n = 0;
	int choice;
	int i, j, col, k, fn;
	double ymin, ymax;
	char buf[32];
	TFun f;

	SetConsoleCP(65001);
	SetConsoleOutputCP(65001);
	setlocale(LC_ALL, ".UTF8");
	setlocale(LC_NUMERIC, "C");
	srand((unsigned)time(NULL));

	printf(" ******************************************************\n");
	printf(" *        Курсовой проект по дисциплине ОПиА          *\n");
	printf(" * Тема: Разработка программы анализа функций         *\n");
	printf(" * Выполнил: Войтенко А.А., группа бИД 261            *\n");
	printf(" * Вариант 5                                          *\n");
	printf(" *                                                    *\n");
	printf(" *        sin(x^2 + 1/x + x^(1/3))                    *\n");
	printf(" * Y(x) = ------------------------ * 10^-6            *\n");
	printf(" *          tg(e^(cos(sqrt(x))))                      *\n");
	printf(" *                                                    *\n");
	printf(" *        | sin(2.3x - 1),   если x > 2.5             *\n");
	printf(" * V(x) = | 1 - 3ln|1 - x|,  если 0 <= x <= 2.5       *\n");
	printf(" *        | 2 - x,           если x < 0               *\n");
	printf(" ******************************************************\n\n");
	printf("Дробные числа вводите через точку, например: 0.5\n");

	do {
		printf("\nМЕНЮ\n");
		printf("1. Значение Y(x)\n");
		printf("2. Значение V(x)\n");
		printf("3. Таблица Y(x)\n");
		printf("4. Таблица V(x)\n");
		printf("5. График\n");
		printf("6. Набор значений x\n");
		printf("7. 10 значений от xmin с шагом dx\n");
		printf("8. N случайных x из интервала (xmin, xmax)\n");
		printf("9. Выход\n");
		choice = get_i("Ваш выбор: ", 1, 9);
		switch (choice) {
		case 1:
		case 2:
			f = (choice == 1) ? func_y : func_v;
			x = get_d("Введите x: ");
			res = f(x);
			if (!OK(res))
				printf("x = %.4lf не входит в ОДЗ\n", x);
			else if (choice == 1)
				printf("Y(%.4lf) = %.6e\n", x, res);
			else
				printf("V(%.4lf) = %.4lf\n", x, res);
			break;
		case 3:
		case 4:
			f = (choice == 3) ? func_y : func_v;
			xn = get_d("Введите xn: ");
			xk = get_d("Введите xk: ");
			h = get_d("Введите шаг h: ");
			type = get_i("Вид интервала: 1 - (xn, xk), 2 - [xn, xk), "
				"3 - (xn, xk], 4 - [xn, xk]: ", 1, 4);
			n = func_tabl(f, xn, xk, h, type, mas_x, mas_res, &trunc);
			if (n == 0) {
				printf("Нет точек: нужно xn < xk и h > 0\n");
			}
			else {
				func_print(mas_x, mas_res, n, choice == 3);
				if (trunc)
					printf("Таблица обрезана: показано первых %d точек\n", N_MAX);
			}
			break;
		case 5:
			fn = get_i("Какую функцию рисовать? 1 - Y, 2 - V: ", 1, 2);
			f = (fn == 1) ? func_y : func_v;
			xn = get_d("Введите xn: ");
			xk = get_d("Введите xk: ");
			h = get_d("Введите шаг h: ");
			n = func_tabl(f, xn, xk, h, 4, mas_x, mas_res, &trunc);
			k = func_minmax(mas_res, n, &ymin, &ymax);
			if (n == 0) {
				printf("Нет точек: нужно xn < xk и h > 0\n");
			}
			else if (k == 0) {
				printf("Нет точек для графика: все x вне ОДЗ\n");
			}
			else {
				printf("min = %.4e, max = %.4e\n", ymin, ymax);
				for (i = 0; i < n; i++) {
					printf("%8.3lf |", mas_x[i]);
					if (!OK(mas_res[i])) {
						printf("вне ОДЗ\n");
						continue;
					}
					col = func_col(mas_res[i], ymin, ymax);
					for (j = 0; j < col; j++)
						printf(" ");
					printf("*\n");
				}
				if (trunc)
					printf("График обрезан: показано первых %d точек\n", N_MAX);
			}
			break;
		case 6:
			fn = get_i("Какую функцию считать? 1 - Y, 2 - V: ", 1, 2);
			f = (fn == 1) ? func_y : func_v;
			n = get_i("Сколько будет x? ", 1, N_MAX);
			for (i = 0; i < n; i++) {
				sprintf(buf, "x%d = ", i + 1);
				mas_x[i] = get_d(buf);
			}
			func_set(f, mas_x, n, mas_res);
			func_print(mas_x, mas_res, n, fn == 1);
			break;
		case 7:
			fn = get_i("Какую функцию считать? 1 - Y, 2 - V: ", 1, 2);
			f = (fn == 1) ? func_y : func_v;
			xn = get_d("Введите xmin: ");
			h = get_d("Введите шаг dx: ");
			n = 10;
			for (i = 0; i < n; i++)
				mas_x[i] = xn + i * h;
			func_set(f, mas_x, n, mas_res);
			func_print(mas_x, mas_res, n, fn == 1);
			break;
		case 8:
			fn = get_i("Какую функцию считать? 1 - Y, 2 - V: ", 1, 2);
			f = (fn == 1) ? func_y : func_v;
			n = get_i("Сколько будет x (N)? ", 1, N_MAX);
			xn = get_d("Введите xmin: ");
			xk = get_d("Введите xmax: ");
			if (xn >= xk) {
				printf("xmin должен быть меньше xmax\n");
			}
			else {
				for (i = 0; i < n; i++)
					mas_x[i] = func_rand(xn, xk);
				func_set(f, mas_x, n, mas_res);
				func_print(mas_x, mas_res, n, fn == 1);
			}
			break;
		case 9:
			printf("Работа завершена\n");
			break;
		}
	} while (choice != 9);
	return 0;
}