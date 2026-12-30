/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <assert.h> /* assertion Checking */
#include <string.h> /* memcpy, memmove */
#include <stdlib.h> /* memory allocation */

#include "sort.h" /* sort API */

#define NOT_SORTED (-1)
#define FAIL (1)
#define SUCCESS (0)

struct sll_node
{
    void* data;
    struct sll_node* next;
};

/********** Helper Functions  **********/ 

static void Swap(void* data1, void* data2, size_t element_size)
{
    size_t i = 0;
    char tmp;

    for (i = 0; i < element_size; ++i)
    {
        tmp = ((char*)data1)[i];
        ((char*)data1)[i] = ((char*)data2)[i];
        ((char*)data2)[i] = tmp;
    } 
}

static void* FindMin(void* arr, size_t i , size_t size,size_t element_size, sort_compare_t compare, void* param)
{
    void* min = (char*)arr + (i * element_size);
    int result = 0;
    size_t j = 0;

    for (j = i + 1; j < size; j++) 
    {
        result = compare((char*)arr + (j * element_size), min, param);
        if (0 > result) 
        {
            min = (char*)arr + (j * element_size);
        }
    }

    return (min);
}

static void SortByDigit(int* arr, size_t size, int mul)
{
    int count[10] = {0};
    size_t i = 0;
    int digit = 0;
    int* output = (int*)malloc(size * sizeof(int));

    if (NULL == output) 
    {
        return;
    }

    for (i = 0; i < size; i++) 
    {
        digit = (arr[i] / mul) % 10;
        count[digit]++;
    }

    for (i = 1; i < 10; i++) 
    {
        count[i] += count[i-1];
    }

    for (i = size; i > 0; i--) 
    {
        digit = (arr[i - 1] / mul) % 10;
        output[count[digit] - 1] = arr[i - 1];
        count[digit]--;
    }

    for (i = 0; i < size; i++) 
    {
        arr[i] = output[i];
    }

    free(output);
    output = NULL;
}

static void Merge(void* base, void* tmp, size_t left, size_t mid, size_t right, size_t element_size, sort_compare_t compare, void* param)
{
    size_t left_index = left;
    size_t mid_index = mid + 1;
    size_t tmp_index = left;

    while (left_index <= mid && mid_index <= right) 
    {
        if (0 >= compare((char*)base + left_index * element_size,(char*)base + mid_index * element_size,param)) 
        {
            memcpy((char*)tmp + tmp_index * element_size , (char*)base + left_index * element_size, element_size);
            left_index++;
        }
        else 
        {
            memcpy((char*)tmp+ tmp_index * element_size, (char*)base + mid_index * element_size, element_size);
            mid_index++;
        } 
        
        tmp_index++;
    }

    while (left_index <= mid) 
    {
        memcpy((char*)tmp + tmp_index * element_size, (char*)base + left_index * element_size, element_size);
        left_index++;
        tmp_index++;
    }

    while (mid_index <= right) 
    {
        memcpy((char*)tmp + tmp_index * element_size, (char*)base + mid_index * element_size, element_size);
        mid_index++;
        tmp_index++;
    }
    
    memcpy((char*)base + left * element_size,(char*)tmp + left * element_size, (right - left + 1) * element_size);
}

static void MergeSortRec(void* base, void* tmp, size_t left, size_t right, size_t element_size, sort_compare_t compare, void* param)
{
    size_t mid = 0;

    if (left >= right)
    {
        return;
    }

    mid = left + (right - left) / 2;

    MergeSortRec(base, tmp, left , mid , element_size,  compare,param);
    MergeSortRec(base, tmp, mid + 1, right, element_size, compare, param);

    Merge(base, tmp,  left, mid, right,  element_size, compare, param);
}

static size_t Partition(void* base, size_t left, size_t right, size_t element_size, sort_compare_t compare, void* param)
{
    size_t pivot = right;
    size_t scan_index = left;
    size_t store_index = left;

    while (scan_index < right) 
    {
        if (0 >= compare((char*)base + scan_index * element_size, (char*)base + pivot * element_size, param)) 
        {
            Swap((char*)base + scan_index * element_size, (char*)base + store_index * element_size, element_size);
            store_index++;
        }
        scan_index++;
    }

    Swap((char*)base + store_index * element_size, (char*)base + pivot * element_size, element_size);

    return (store_index);
}

static void QuickSortRec(void* base, size_t left, size_t right, size_t element_size, sort_compare_t compare, void* param)
{
    size_t pivot_index = 0;

    if (left >= right)
    {
        return;
    }
    
    pivot_index = Partition(base, left, right, element_size, compare, param);

    if (pivot_index > left)
    {
        QuickSortRec(base,left, pivot_index - 1, element_size, compare, param);
    }

    QuickSortRec(base, pivot_index + 1, right, element_size, compare, param);
}

static int BinarySearchHelper(const int* arr, int left, int right, size_t size, int target)
{
    int mid = 0;

    if (left > right) 
    {
        return (-1);
    }

    mid = left +(right- left) / 2;

    if (target == arr[mid]) 
    {
        return (mid);
    }
    else if (arr[mid] > target) 
    {
        return BinarySearchHelper(arr,left, mid - 1 ,size,target);
    }   
    else 
    {
        return BinarySearchHelper(arr,mid + 1, right ,size,target);
    }
}

static sll_iterator_t SLLMerge(sll_iterator_t left, sll_iterator_t right,sort_compare_t compare, void* param)
{
    struct sll_node dummy;
    sll_iterator_t tail = NULL;
    
    tail = &dummy;
    dummy.next = NULL;
    dummy.data = NULL;

    while (NULL != left && NULL != right) 
    {
        if (0 >= compare(left->data, right->data, param)) 
        {
            tail->next = left;
            left = left->next;
        }
        else
        {
            tail->next = right;
            right = right->next;
        }

        tail = tail->next;
    }

    if (NULL != left) 
    {
        tail->next = left;
    }

    else 
    {
        tail->next = right;
    }

    return (dummy.next);
}

static void SLLSplit(sll_iterator_t head, sll_iterator_t* left, sll_iterator_t* right)
{
    sll_iterator_t slow = head;
    sll_iterator_t fast = head->next;

    while (NULL != fast && NULL != fast->next) 
    {
        slow = slow->next;
        fast = fast->next->next;
    }

    *right = slow->next;
    slow->next = NULL;
    *left = head;  
}

void HeapifyDown(int* arr, size_t heap_size, size_t index)
{
    size_t left = 0;
    size_t right = 0;
    size_t largest = 0;

    while (1)
    {
        left = 2 * index + 1;
        right = 2 * index + 2;
        largest = index;

        if (left < heap_size && arr[left] > arr[largest])
        {
            largest = left;
        }

        if (right < heap_size && arr[right] > arr[largest])
        {
            largest = right;
        }

        if (largest == index)
        {
            break;
        }

        {
            int temp = arr[index];
            arr[index] = arr[largest];
            arr[largest] = temp;
        }

        index = largest;
    }
}
/********* API Functions **********/
void BubbleSort(void* arr, size_t size, size_t element_size, sort_compare_t compare,void* param)
{
    size_t i = 0;
    size_t j = 0;
    int is_sorted = 0;
    int result = 0;

    assert(NULL != arr);
    assert(NULL != compare);

    for (i = 0; i + 1 < size ; i++) 
    {
        is_sorted = 0;

        for (j = 0; j < size - i - 1; j++) 
        {
            result = compare((char*)arr +( j * element_size), (char*)arr + ((j + 1) * element_size), param);
            if (0 < result) 
            {
                Swap((char*)arr +( j * element_size), (char*)arr + ((j +1) * element_size),  element_size);

                is_sorted = 1;
            }
        }

        if (0 == is_sorted) 
        {
            return;
        }
    } 
}

void SelectionSort(void* arr, size_t size, size_t element_size, sort_compare_t compare,void* param)
{
    size_t i = 0;
    void* min = NULL;

    assert(NULL != arr);
    assert(NULL != compare);

    for (i = 0; i + 1 < size ; i++) 
    {   
        min = FindMin(arr, i, size, element_size, compare, param);

        Swap(min, (char*)arr + (i * element_size), element_size);
    }
}

void InsertionSort(void* arr, size_t size, size_t element_size, sort_compare_t compare, void* param)
{
    size_t i = 0;
    size_t j = 0;
    void* key = NULL;

    assert(NULL != arr);
    assert(NULL != compare);

    key = (void*)malloc(element_size);
    if (NULL == key) 
    {
        return;
    }

    for (i = 1; i < size; i++) 
    {
        memcpy(key,((char*)arr + (i * element_size)) , element_size);
        j = i;

        while (0 < j && 0 < compare((char*)arr + ((j - 1) * element_size),(char*)key,param)) 
        {
            memmove((char*)arr + (j * element_size), (char*)arr + ((j -1) * element_size), element_size);
            j--;
        }

        memcpy((char*)arr + (j * element_size), key, element_size);
    }

    free(key);
    key = NULL;
}

void CountingSort(int* arr, size_t size)
{
    int max = 0;
    int min = 0;
    size_t range = 0;
    size_t i = 0;
    size_t count_arr_i = 0;
    int* count_arr = NULL;

    assert(NULL != arr);

    max = arr[0];
    min = arr[0];

    for (i = 1; i < size; i++)
    { 
        if (arr[i] > max) 
        {
            max = arr[i];
        }
        if (arr[i] < min) 
        {
            min = arr[i];
        }
    }
    
    range = (size_t)(max - min + 1);

    count_arr = (int*)calloc(max + 1, sizeof(int));
    if (NULL == count_arr) 
    {
        return;
    }

    for (i = 0; i < size; i++) 
    {
        count_arr[arr[i] - min]++;
    }

    for (i = 0; i < range; i++) 
    {
        while (0 != count_arr[i]) 
        {
            arr[count_arr_i] = (int)i + min;
            --count_arr[i];
            count_arr_i++;
        }
    }

    free(count_arr);
    count_arr = NULL;
}

void RadixSort(int* arr, size_t size)
{
    int max = 0;
    int mult = 1;
    size_t i = 0;

    assert(NULL != arr);

    max = arr[0];

    for (i = 1; i < size; i++)
    { 
        if (arr[i] > max) 
        {
            max = arr[i];
        }
    }

    while (0 < (max / mult)) 
    {
        SortByDigit(arr,size, mult);
        mult *= 10;
    }
}

int MergeSort(void* base, size_t num_elements, size_t element_size,sort_compare_t compare, void* param)
{
    void* tmp = NULL;

    if (2 > num_elements) 
    {
        return (FAIL);
    }

    assert(NULL != base);
    assert(NULL != compare);

    tmp = (void*)malloc(element_size * num_elements);
    if (NULL == tmp) 
    {
        return (FAIL);
    }

    MergeSortRec(base, tmp, 0,num_elements - 1, element_size, compare, param);

    free(tmp);
    tmp = NULL;

    return (SUCCESS);
}

void QuickSort(void* base, size_t num_elements, size_t element_size, sort_compare_t compare, void* param)
{
    if (2 > num_elements) 
    {
        return;
    }

    assert(NULL != base);
    assert(NULL != compare);

    QuickSortRec(base, 0, num_elements - 1, element_size, compare, param);
}

int BinarySearchIterative(const int* arr, size_t size, int target)
{
    int left = 0;
    int right = 0;
    int mid = 0;

    assert(NULL != arr);

    right = size - 1;

    while (left <= right) 
    {
        mid = left + (right - left) / 2;

        if (target == arr[mid]) 
        {
            return mid;
        }
        else if (arr[mid] > target) 
        {
            right = mid - 1;
        }   
        else 
        {
            left = mid + 1;
        }
    }

    return (NOT_SORTED);
}

int BinarySearchRec(const int* arr, size_t size, int target)
{
    assert(NULL != arr);

    if (0 == size) 
    {
        return (NOT_SORTED);
    }

    return BinarySearchHelper(arr,0,size - 1, size, target);
}

sll_iterator_t SLLMergeSort(sll_iterator_t head, sort_compare_t compare, void* param)
{
    sll_iterator_t left = NULL;
    sll_iterator_t right = NULL;

    if (NULL == head || NULL == head->next) 
    {
        return (head);
    }

   SLLSplit(head, &left, &right);

   left = SLLMergeSort(left, compare, param);
   right = SLLMergeSort(right, compare, param);

   return (SLLMerge(left, right,compare,param));
}

void HeapSort(int* arr, size_t size)
{
    size_t i = 0;
    int tmp = 0;

   i = size / 2;

    while (i > 0)
    {
        --i;
        HeapifyDown(arr, size, i);
    }


    for (i = size - 1; i > 0; i--) 
    {
        tmp = arr[0];
        arr[0] = arr[i];
        arr[i] = tmp;

        HeapifyDown(arr, i, 0);
    }
}


