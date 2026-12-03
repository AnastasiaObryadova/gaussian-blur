#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "gaussian_smoothing.h"
#include "gaussian_pyramid.h"
// Примечание: структура ImageResizeObj и функция resize_image_area() не входят в репозиторий

Pyramid * PyramidPreparation(int LevelsNum, int fwidth, int fheight, Pyramid* objPyramid){//Выделение памяти под структуру пирамиды (вызывается один раз при инициализации)
    
    objPyramid= malloc(sizeof(Pyramid));
    if (objPyramid == NULL){
        return NULL;
    }
    objPyramid->LevelsNum = LevelsNum;
    objPyramid->fheight = fheight;
    objPyramid->fwidth = fwidth;
    objPyramid->Arr =  malloc(objPyramid->LevelsNum * sizeof(char*));//промежуточный массив после сглаживания до уменьшения
    if (objPyramid->Arr == NULL){
        return NULL;
    }
    for(int i = 0; i<objPyramid->LevelsNum;i++){
        objPyramid->Arr[i] = malloc(fwidth * fheight * sizeof(char));
        if (objPyramid->Arr[i] == NULL) {
            // Освобождение уже выделенной памяти при ошибке
            for (int j=0; j<i; j++) {
                free(objPyramid->Arr[j]);
            }
            free(objPyramid->Arr);
            free(objPyramid);
            return NULL;
        }
        memset(objPyramid->Arr[i], 0, fwidth * fheight * sizeof(char));
    }
    objPyramid->ArrOfData =  malloc(objPyramid->LevelsNum * sizeof(char*));//массив указателей
    
    if (objPyramid->ArrOfData == NULL) {
        free(objPyramid->Arr);
        free(objPyramid);
        return NULL;
        
    }

    for(int i = 0; i<objPyramid->LevelsNum;i++){
        objPyramid->ArrOfData[i] = malloc(fwidth * fheight * sizeof(char));
        if (objPyramid->ArrOfData[i] == NULL) {
            // Освобождение уже выделенной памяти при ошибке
            for (int j=0; j<i; j++) {
                free(objPyramid->ArrOfData[j]);
            }
            free(objPyramid->ArrOfData);
            free(objPyramid->Arr);
            free(objPyramid);
            return NULL;
        }
        memset(objPyramid->ArrOfData[i], 0, fwidth * fheight * sizeof(char));
    }
    
    ImageResizeObj* resizeIm = malloc(sizeof(ImageResizeObj));
    if (resizeIm == NULL) {
        for (int i=0; i<LevelsNum; i++) {
            free(objPyramid->ArrOfData[i]);
        }
        free(objPyramid->ArrOfData);
        free(objPyramid->Arr);
        free(objPyramid);
        return NULL;
    }
    // Здесь выполняется заполнение параметров структуры уменьшения изображения ImageResizeObj (отсутствует)
    objPyramid->resizeIm = resizeIm;


    return objPyramid;
}
Pyramid* PyramidF(Pyramid* objPyramid, param * ArPar){//Построение пирамиды для текущего кадра
    //нулевой уровень пирамиды - начальное изображение без обработки
    for(int a = 0; a < ArPar->fheight; a++){ 
            for(int b = 0; b<ArPar->fwidth; b++){
                objPyramid->ArrOfData[0][a * 640 + b] = ArPar->data[a * 640 + b];
            }
    }

    ArPar->BottomBorder = 480;
    ArPar->RightBorder = 640;

    char array [ArPar->fheight * ArPar->fwidth * sizeof(char)];

    for(int i = 1; i<objPyramid->LevelsNum;i++){//создание остальных уровней пирамиды

        ArPar->data = objPyramid->ArrOfData[i-1];
        
        char* S = GaussianSmoothing(ArPar);

        for(int a = 0; a < ArPar->fheight; a++){  
            for(int b = 0; b<ArPar->fwidth; b++){
                objPyramid->Arr[i][a * 640 + b] = S[a * 640 + b];
            }
        }

        int nextHeight = objPyramid->fheight / pow(2, i);
        int nextWidth = objPyramid->fwidth / pow(2, i);

        // Вызов функции уменьшения изображения
        resize_image_area(objPyramid->resizeIm);

        // Уменьшение области сглаживания вслед за изображением
        ArPar->BottomBorder = nextHeight;
        ArPar->RightBorder = nextWidth;

        for (int a = 0; a < nextHeight; a++) {
            for (int b = 0; b < nextWidth; b++) {
                objPyramid->ArrOfData[i][a * 640 + b] = array[a * nextWidth + b];
            }
        }
    }
    return objPyramid;
}
void PyramidDelete(Pyramid* objPyramid) {
    if (objPyramid == NULL) return;

    // Освобождение каждого уровня пирамиды
    if (objPyramid->ArrOfData != NULL) {
        for (int i = 0; i < objPyramid->LevelsNum; i++) {
            free(objPyramid->ArrOfData[i]);
        }
        free(objPyramid->ArrOfData);
    }

    if (objPyramid->Arr != NULL) {
        free(objPyramid->Arr);
    }

    if (objPyramid->resizeIm != NULL) {
        free(objPyramid->resizeIm);
    }

    free(objPyramid);
}








