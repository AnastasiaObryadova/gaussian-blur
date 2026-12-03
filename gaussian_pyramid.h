#ifndef GAUSSIAN_PYRAMID_H
#define GAUSSIAN_PYRAMID_H
#ifdef __cplusplus
extern "C" {
#endif
 
#include "gaussian_smoothing.h"

//не входит в репозиторий
typedef struct ImageResizeObj ImageResizeObj;

//Параметры функции PyramidF
typedef struct {   
    int LevelsNum;//количество уровней
    int fwidth;//ширина фрейма
    int fheight;//высота фрейма
    char ** ArrOfData; //указатель на массив изображений разных уровней
    char ** Arr;//промежуточный массив
    ImageResizeObj* resizeIm; //входные данные для функции уменьшения размера изображения
}Pyramid;

/**
 Выделение памяти
 LevelsNum Количество уровней пирамиды
 fwidth Максимальная ширина изображения
 fheight Максимальная высота изображения
 Pyramid * Объект структуры пирамиды для дальнейшего заполнения данными
 */
Pyramid * PyramidPreparation(int LevelsNum, int fwidth, int fheight, Pyramid* objPyramid);

/**
 Нахождение пирамиды
 ArPar Объект структуры параметров для сглаживания, заполненный пользователем
 возвращает Pyramid * Объект структуры пирамиды (созданная пирамида)
 */
Pyramid* PyramidF(Pyramid* objPyramid, param * ArPar);

//Освобождение памяти
void PyramidDelete(Pyramid* objPyramid);

#ifdef __cplusplus
}
#endif

#endif