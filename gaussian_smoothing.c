#define _USE_MATH_DEFINES
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "gaussian_smoothing.h"
// Примечание: функции run_on_core(), wait_core() не входят в репозиторий

#define DEG_2 14
#define CORE 1
#define Part_Frame_percent 0.45//0 ядро будет обрабатывать 45% изображения
#define GAUSS_SCALE pow(2,DEG_2)//для использования целых чисел вместо дробных в свертке

GaussCore * PFilterCore = NULL;//указатель на структуру

char * mDataH = NULL;//промежуточный массив для сглаживания. после горизонтального до вертикального

GaussCore * FilterCoreCreate(double StdDev){//создание ядра фильтра
    GaussCore * objFilterCore = malloc(sizeof(GaussCore));
    if (objFilterCore == NULL){
        return NULL;
    }

    int Size;//размер фильтра
    Size = (int)(4.5 * StdDev);
    if(Size % 2 == 0){
        Size += 1;
    }
    
    objFilterCore->FilterSize = Size;
    objFilterCore->FilterCore =  malloc(Size * sizeof(int));
    if (objFilterCore->FilterCore == NULL){
        free(objFilterCore);
        return NULL;
    }
    int distance;
    int CenterPixel = Size/2; //индекс центрального пикселя
    double SumWeight = 0;
   
    for (int FilterPixel = 0; FilterPixel <= CenterPixel; FilterPixel++){//проход по половине ядра для назначения весов
        
        distance = CenterPixel - FilterPixel;//расстояние от центрального пикселя
        objFilterCore->FilterCore[FilterPixel]=(int)(((1 / (StdDev * sqrt(2 * M_PI))) * exp(-(pow(distance, 2)) / (2 * pow(StdDev, 2)))) * GAUSS_SCALE);//определение весов первой половины ядра
        objFilterCore->FilterCore[Size-FilterPixel-1]=objFilterCore->FilterCore[FilterPixel];//дублирование весов на вторую половину
        
        SumWeight += objFilterCore->FilterCore[FilterPixel] * 2;

    }
    SumWeight -= objFilterCore->FilterCore[CenterPixel];// вычитание веса центрального пикселя, который был прибавлен дважды
    
    // Нормализация
    for(int i=0; i<Size; i++) {
        double normalized_weight = ((double)objFilterCore->FilterCore[i]) / SumWeight; 
        int new_weight = (int)round(normalized_weight * GAUSS_SCALE); 
        objFilterCore->FilterCore[i] = new_weight;
    }
    return objFilterCore;
}

int GaussianHorizontal(int Pparam){//горизонтальное сглаживание
    Cparam * Par = (Cparam *) Pparam;
    int sum;
    //извлечение параметров
    int Size = Par->PFilterCore->FilterSize;//размер фильтра
    int * P = Par->PFilterCore->FilterCore;//ядро фильтра (массив с весами яркости для пикселей)
    char * data = Par->data;//исходное изображение
    char *DataH = Par->mDataHV;//промежуточное изображение сглаженное горизонтально
    int LeftBorder = Par->LeftBorder;
    int RightBorder = Par->RightBorder;// < невключительно, поэтому на 1 больше
    int fwidth = Par->fwidth;

    //границы области сглаживания
    int TB = Par->TB;
    int BB = Par->BB;
    int LB = Par->LB;
    int RB = Par->RB;

    int Size2 = Size/2;
    
    //горизонтальное сглаживание
    for(int row = TB; row<BB; row++){//проход по строкам изображения
        int n = fwidth * row;//замена часто используемой константы
        //левая часть
        for(int column = LB; column < LeftBorder ;column++){//проход по столбцам изображения, кроме границ (центральный пиксель)
            sum = 0;
            for (int FilterPixel = (Size2)+1; FilterPixel < Size; FilterPixel++){//проход по области фильтра
            int SFP = (Size-1 - FilterPixel);//симметричный пиксель
                if(((Size2)-SFP)> column){//если симметричный левый пиксель выходит за границу кадра
                    sum+=data[column + (FilterPixel - Size2) + n] * P[FilterPixel] * 2;//сумма яркостей * коэффициенты
                }
                else{
                    sum+=data[column + (FilterPixel - Size2) + n] * P[FilterPixel];
                    sum+=data[column + (SFP - Size2) + n] * P[FilterPixel];
                }
            }
            sum+=data[column + n] * P[(Size2)];
            DataH[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
            
        }
        //центральная часть
        for(int column = LeftBorder; column < RightBorder ;column++){//проход по столбцам изображения, кроме границ (центральный пиксель)
            sum = 0;
            for (int FilterPixel = 0; FilterPixel < Size; FilterPixel++){//проход по области фильтра
                sum+=data[column - Size2 + FilterPixel + n] * P[FilterPixel];//сумма яркостей * коэффициенты
                
            }
            DataH[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
            
        }
        //правая часть
        for(int column = RightBorder; column < RB;column++){//(центральный пиксель)
            sum = 0;
            for (int FilterPixel = 0; FilterPixel < (Size2); FilterPixel++){//проход по области фильтра
                int SFP = (Size-1 - FilterPixel);//симметричный пиксель
                if((SFP - Size2) >= RB - column){//если симметричный пиксель выходит за границу кадра
                    sum+=data[column + (FilterPixel - Size2) + n] * P[FilterPixel] * 2;//сумма яркостей * коэффициенты
               
                }
                else{
                    sum+=data[column + (FilterPixel - Size2) + n] * P[FilterPixel];
                    sum+=data[column + (SFP - Size2) + n] * P[FilterPixel];
                }
            }
            sum+=data[column + n] * P[(Size2)];
            DataH[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
            
        }
    }
    return 0;
}

int GaussianVertical(int Pparam){//сглаживание половины картинки 0 ядром
    Cparam * Par = (Cparam *) Pparam;
    int sum;
    
    //извлечение параметров
    int Size = Par->PFilterCore->FilterSize;//размер фильтра
    int * P = Par->PFilterCore->FilterCore;//ядро фильтра (массив с весами яркости для пикселей)
    char * data = Par->data;//исходное изображение
    char *mDataHV = Par->mDataHV;
    int LeftBorder = Par->LeftBorder;
    int RightBorder = Par->RightBorder;// < невключительно, поэтому на 1 больше
    int TopBorder = Par->TopBorder;
    int BottomBorder = Par->BottomBorder;
    int fwidth = Par->fwidth;

    int TB = Par->TB;
    int BB = Par->BB;

    int Size2 = Size/2;

    //вертикальное сглаживание
    for(int column = LeftBorder; column<RightBorder; column++){//проход по столбцам изображения
        //верхняя часть


        for(int row = TB; row < TopBorder ;row++){//центральный пиксель
            sum = 0;
            int n = fwidth * row;
            int m = fwidth * (row - Size2);
            for (int FilterPixel = (Size2)+1; FilterPixel < Size; FilterPixel++){//проход по области фильтра
                int SFP = (Size-1 - FilterPixel);//симметричный пиксель
                if(((Size2)-SFP)> row - TB){//если симметричный пиксель выходит за границу кадра
                    sum+=data[column + m + FilterPixel * fwidth] * P[FilterPixel] * 2;//сумма яркостей * коэффициенты
               
                }
                else{
                    sum+=data[column + m + FilterPixel * fwidth] * P[FilterPixel];
                    sum+=data[column + m + SFP * fwidth] * P[FilterPixel];
                }
            }
            sum+=data[column + n] * P[(Size2)];
            mDataHV[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
            
        }
        //центральная часть
        for(int row = TopBorder; row < BottomBorder;row++){//проход по строкам изображения
            int n = fwidth * row;
            int m = fwidth * (row - Size2);
            sum = 0;
            for (int FilterPixel = 0; FilterPixel < Size; FilterPixel++){//проход по области фильтра
                sum+=data[column + m + FilterPixel * fwidth] * P[FilterPixel];//сумма яркостей * коэффициенты
            }
            mDataHV[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
        }
        //нижняя часть
        for(int row = BottomBorder; row < BB;row++){// (центральный пиксель)
            sum = 0;
            int n = fwidth * row;
            int m = fwidth * (row - Size2);
            for (int FilterPixel = 0; FilterPixel < (Size2); FilterPixel++){//проход по области фильтра
                int SFP = (Size-1 - FilterPixel);//симметричный пиксель
                if((SFP - (Size2))>= BB - row){//если симметричный пиксель выходит за границу кадра
                    sum+=data[column + m + FilterPixel * fwidth] * P[FilterPixel] * 2;//сумма яркостей * коэффициенты
                
                }
                else{
                    sum+=data[column + m + FilterPixel * fwidth] * P[FilterPixel];
                    sum+=data[column + m + SFP * fwidth] * P[FilterPixel];
                }
            }
            sum+=data[column + n] * P[(Size2)];
            mDataHV[column + n] = sum >> DEG_2;//оптимизация вместо /GAUSS_SCALE;//изменение яркости центрального пикселя
            
        }
    }
    return 0;
}

void GaussDelete(param **ArPar) {
    if (PFilterCore != NULL){
        free(PFilterCore);
    }
    // Освобождение mDataHV, если выделено
    if (PFilterCore != NULL){
        free(ArPar[0]->mDataHV);
        ArPar[0]->mDataHV = NULL;
        ArPar[2]->mDataHV = NULL;
        ArPar[3]->mDataHV = NULL;
        ArPar[1]->mDataHV = NULL;
    }
     for (int i = 0; i < 4; i++) {
        if (ArPar[i] != NULL) {
            // Освобождение параметра
            free(ArPar[i]);
            ArPar[i] = NULL;
        }
    }

    // Освобождение массива указателей
    free(ArPar);
}

param * GaussPreparation(int frameWidth, int frameHeight, double StdDev){
    PFilterCore = FilterCoreCreate(StdDev);

    param *ArPar = malloc(sizeof(param*));
    if (ArPar == NULL) {
        return NULL;
    }
    
    if(PFilterCore == NULL){
        return NULL; 
    }
    
    mDataH = malloc(frameWidth * frameHeight * sizeof(char));
    if (mDataH == NULL){
        return NULL;
    }

    ArPar->mDataHV = malloc(frameWidth * frameHeight * sizeof(char));
    if (ArPar->mDataHV == NULL){
        return NULL;
    }

    ArPar->PFilterCore = PFilterCore;
    return ArPar;
}

char * GaussianSmoothing(param * ArPar){//основная функция
    Cparam Cparam0h;
    Cparam Cparam1h;
    Cparam Cparam0v;
    Cparam Cparam1v;//внутренний объект для ядра
    Cparam0h.BB = ArPar->BottomBorder;
    Cparam0h.LB = ArPar->LeftBorder;
    Cparam0h.RB = ArPar->RightBorder;
    Cparam0h.TB = ArPar->TopBorder;
    Cparam1h.BB = ArPar->BottomBorder;
    Cparam1h.LB = ArPar->LeftBorder;
    Cparam1h.RB = ArPar->RightBorder;
    Cparam1h.TB = ArPar->TopBorder;
    Cparam0v.BB = ArPar->BottomBorder;
    Cparam0v.LB = ArPar->LeftBorder;
    Cparam0v.RB = ArPar->RightBorder;
    Cparam0v.TB = ArPar->TopBorder;
    Cparam1v.BB = ArPar->BottomBorder;
    Cparam1v.LB = ArPar->LeftBorder;
    Cparam1v.RB = ArPar->RightBorder;
    Cparam1v.TB = ArPar->TopBorder;

    Cparam0h.PFilterCore = ArPar->PFilterCore;
    Cparam0h.data = ArPar->data;//задаем исходное изображение для горизонтального сглаживания
    Cparam0h.BottomBorder = ArPar->TopBorder + (ArPar->BottomBorder - ArPar->TopBorder ) * Part_Frame_percent;
    Cparam0h.TopBorder = ArPar->TopBorder;
    Cparam0h.LeftBorder = ArPar->LeftBorder + (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam0h.RightBorder = ArPar->RightBorder - (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam0h.mDataHV = mDataH;
    Cparam0h.fheight = ArPar->fheight;
    Cparam0h.fwidth = ArPar->fwidth;
    
    Cparam1h.PFilterCore = ArPar->PFilterCore;
    Cparam1h.data = ArPar->data;
    Cparam1h.BottomBorder = ArPar->BottomBorder;
    Cparam1h.TopBorder = Cparam0h.BottomBorder;
    Cparam1h.LeftBorder = ArPar->LeftBorder+ (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam1h.RightBorder = ArPar->RightBorder- (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam1h.mDataHV = mDataH;
    Cparam1h.fheight = ArPar->fheight;
    Cparam1h.fwidth = ArPar->fwidth;
    
    Cparam0v.PFilterCore = ArPar->PFilterCore;
    Cparam0v.data = mDataH;
    Cparam0v.BottomBorder = ArPar->BottomBorder - (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam0v.TopBorder = ArPar->TopBorder + (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam0v.LeftBorder = ArPar->LeftBorder;
    Cparam0v.RightBorder = ArPar->LeftBorder + (ArPar->RightBorder - ArPar->LeftBorder)* Part_Frame_percent;
    Cparam0v.mDataHV = ArPar->mDataHV;
    Cparam0v.fheight = ArPar->fheight;
    Cparam0v.fwidth = ArPar->fwidth;
    
    Cparam1v.PFilterCore = ArPar->PFilterCore;
    Cparam1v.data = mDataH;
    Cparam1v.BottomBorder = ArPar->BottomBorder - (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam1v.TopBorder = ArPar->TopBorder + (Cparam0h.PFilterCore->FilterSize)/2;
    Cparam1v.LeftBorder = ArPar->LeftBorder + (ArPar->RightBorder - ArPar->LeftBorder)* Part_Frame_percent;
    Cparam1v.RightBorder = ArPar->RightBorder;
    Cparam1v.mDataHV = ArPar->mDataHV;
    Cparam1v.fheight = ArPar->fheight;
    Cparam1v.fwidth = ArPar->fwidth;
    
    run_on_core(CORE, GaussianHorizontal, (int)&Cparam1h);//запуск ядра 1 для выполнения GaussianSmoothing

    GaussianHorizontal((int)&Cparam0h);//"запуск" 0 core
    wait_core(CORE, 5000);
    
    run_on_core(CORE, GaussianVertical, (int)&Cparam1v);//запуск ядра 1 для выполнения GaussianSmoothing
    GaussianVertical((int)&Cparam0v);//0 ядро
    wait_core(CORE, 5000);

    return Cparam1v.mDataHV;
}






