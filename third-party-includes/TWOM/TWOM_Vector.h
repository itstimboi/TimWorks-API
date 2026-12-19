#ifndef TWOM_VECTOR_H
#define TWOM_VECTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

/*
        ,-.-.    ,----.    _,.----.  ,--.--------.   _,.---._                 
 ,--.-./=/ ,/ ,-.--` , \ .' .' -   \/==/,  -   , -\,-.' , -  `.   .-.,.---.   
/==/, ||=| -||==|-  _.-`/==/  ,  ,-'\==\.-.  - ,-./==/_,  ,  - \ /==/  `   \  
\==\,  \ / ,||==|   `.-.|==|-   |  . `--`\==\- \ |==|   .=.     |==|-, .=., | 
 \==\ - ' - /==/_ ,    /|==|_   `-' \     \==\_ \|==|_ : ;=:  - |==|   '='  / 
  \==\ ,   ||==|    .-' |==|   _  , |     |==|- ||==| , '='     |==|- ,   .'  
  |==| -  ,/|==|_  ,`-._\==\.       /     |==|, | \==\ -    ,_ /|==|_  . ,'.  
  \==\  _ / /==/ ,     / `-.`.___.-'      /==/ -/  '.='. -   .' /==/  /\ ,  ) 
   `--`--'  `--`-----``                   `--`--`    `--`--''   `--`-`--`--'  

             TWOM - Vector
*/

typedef struct TWOM_Vector
{
    void* data;
    size_t size;
    size_t capacity;
    size_t element_size;
} TWOM_Vector;

/* Initialization */
int TWOM_VectorInit(TWOM_Vector* vector, size_t element_size);

/* Capacity */
int TWOM_VectorReserve(TWOM_Vector* vector, size_t capacity);
int TWOM_VectorResize(TWOM_Vector* vector, size_t new_size);
int TWOM_VectorShrinkToFit(TWOM_Vector* vector);

size_t TWOM_VectorSize(const TWOM_Vector* vector);
size_t TWOM_VectorCapacity(const TWOM_Vector* vector);
int TWOM_VectorEmpty(const TWOM_Vector* vector);

/* Element operations */
int TWOM_VectorPushBack(TWOM_Vector* vector, const void* element);
int TWOM_VectorPopBack(TWOM_Vector* vector, void* output);

int TWOM_VectorInsert(
    TWOM_Vector* vector,
    size_t index,
    const void* element
);

int TWOM_VectorErase(
    TWOM_Vector* vector,
    size_t index
);

int TWOM_VectorGet(
    const TWOM_Vector* vector,
    size_t index,
    void* output
);

int TWOM_VectorSet(
    TWOM_Vector* vector,
    size_t index,
    const void* element
);

/* Access */
void* TWOM_VectorAt(TWOM_Vector* vector, size_t index);
const void* TWOM_VectorAtConst(
    const TWOM_Vector* vector,
    size_t index
);

void* TWOM_VectorFront(TWOM_Vector* vector);
const void* TWOM_VectorFrontConst(const TWOM_Vector* vector);

void* TWOM_VectorBack(TWOM_Vector* vector);
const void* TWOM_VectorBackConst(const TWOM_Vector* vector);

void* TWOM_VectorData(TWOM_Vector* vector);
const void* TWOM_VectorDataConst(const TWOM_Vector* vector);

/* Management */
void TWOM_VectorClear(TWOM_Vector* vector);
void TWOM_VectorSwap(TWOM_Vector* a, TWOM_Vector* b);
void TWOM_VectorFree(TWOM_Vector* vector);

#ifdef __cplusplus
}
#endif

#endif