#ifndef GAUSSIAN_SMOOTHING_H
#define GAUSSIAN_SMOOTHING_H

#ifdef __cplusplus
extern "C" {
#endif

//Параметры функции GaussianSmoothing
typedef struct {
    int FilterSize;
    int *FilterCore;
}GaussCore;
typedef struct {
    char * data; 
    int fwidth;//ширина фрейма в пикселях
    int fheight;//высота фрейма
    int TopBorder;//верхняя граница обрабатываемой области
    int LeftBorder;//левая граница обрабатываемой области
    int RightBorder;//правая граница обрабатываемой области
    int BottomBorder;//нижняя граница обрабатываемой области
    char * mDataHV;//итоговое изображение общее для обоих ядер
    GaussCore *PFilterCore;//общее для обоих ядер
}param;

//Параметры функций GaussianHorizontal и GaussianVertical
typedef struct Cparam //Core parameter. Объект структуры параметров. Заполнение программой
{
    char * data; 
    int fwidth;//ширина фрейма в пикселях
    int fheight;//высота фрейма
    int TopBorder;//верхняя граница рабочей области ядра
    int LeftBorder;//левая граница рабочей области ядра
    int RightBorder;//правая граница рабочей области ядра
    int BottomBorder;//нижняя граница рабочей области ядра
    int TB;//верхняя граница обрабатываемой области 
    int LB;//левая граница обрабатываемой области 
    int RB;//правая граница обрабатываемой области 
    int BB;//нижняя граница обрабатываемой области 
    char * mDataHV;//итоговое изображение общее для обоих ядер
    GaussCore *PFilterCore;//общее для обоих ядер 
}Cparam;

/**
 Выделение памяти.
 frameWidth Максимальная ширина изображения
 frameHeight Максимальная высота изображения
 StdDev Отклонение для сглаживания (например 0.5 или 1.6)
 возвращает param *ArPar Объект структуры параметров для заполнения пользователем
 */
param * GaussPreparation(int frameWidth, int frameHeight, double StdDev);

/**
 Горизонтальное сглаживание
 Pparam Адрес объекта структуры Cparam
 */
int GaussianHorizontal(int Pparam);

/**
 Вертикальное сглаживание
 Pparam Адрес объекта структуры Cparam
 */
int GaussianVertical(int Pparam);

/**
 Основная функция, вызывающая горизонтальное и вертикальное сглаживание
 param *ArPar Объект структуры параметров заполненных пользователем
 char* Результат обработки кадра
 */
char * GaussianSmoothing(param * ArPar);

//Освобождение памяти
void GaussDelete(param **ArPar);

#ifdef __cplusplus
}
#endif

#endif