#ifndef LAB_SORTING_HPP
#define LAB_SORTING_HPP
#include "lab_common.hpp"

using namespace std;

inline void bubbleSort(vector<FareQuote>& arr){
    int n=arr.size();
    for(int i=0; i<n-1; i++){
        for(int j=0; j<n-i-1; j++){
            if(cheaperFare(arr[j+1], arr[j])){
                FareQuote temp=arr[j];
                arr[j]=arr[j+1];
                arr[j+1]=temp;
            }
        }
    }
}

inline void insertionSort(vector<SortKey>& arr){
    int n=arr.size();
    for(int j=1; j<n; j++){
        int i=0;
        while(i<j && smallerSortKey(arr[i], arr[j])){
            i++;
        }

        SortKey m=arr[j];
        for(int k=j; k>i; k--){
            arr[k]=arr[k-1];
        }
        arr[i]=m;
    }
}

inline void selectionSort(vector<TripRank>& arr){
    int n=arr.size();
    for(int i=0; i<n-1; i++){
        int smallest=i;
        for(int j=i+1; j<n; j++){
            if(betterTrip(arr[j], arr[smallest])){
                smallest=j;
            }
        }

        TripRank temp=arr[i];
        arr[i]=arr[smallest];
        arr[smallest]=temp;
    }
}

inline void mergePart(vector<int>& arr, vector<int>& temp, size_t left, size_t right){
    if(right-left<2){
        return;
    }

    size_t mid=left+(right-left)/2;
    mergePart(arr, temp, left, mid);
    mergePart(arr, temp, mid, right);

    size_t i=left;
    size_t j=mid;
    size_t k=left;

    while(i<mid && j<right){
        if(arr[j]<arr[i]){
            temp[k]=arr[j];
            j++;
        }
        else{
            temp[k]=arr[i];
            i++;
        }
        k++;
    }
    while(i<mid){
        temp[k]=arr[i];
        i++;
        k++;
    }
    while(j<right){
        temp[k]=arr[j];
        j++;
        k++;
    }

    for(k=left; k<right; k++){
        arr[k]=temp[k];
    }
}

inline void mergeSort(vector<int>& arr){
    vector<int> temp(arr.size());
    mergePart(arr, temp, 0, arr.size());
}

inline void quickPart(vector<SortKey>& arr, int left, int right){
    if(left>=right){
        return;
    }

    int i=left;
    int j=right;
    SortKey pivot=arr[left+(right-left)/2];

    while(i<=j){
        while(smallerSortKey(arr[i], pivot)){
            i++;
        }
        while(smallerSortKey(pivot, arr[j])){
            j--;
        }
        if(i<=j){
            SortKey temp=arr[i];
            arr[i]=arr[j];
            arr[j]=temp;
            i++;
            j--;
        }
    }

    if(left<j){
        quickPart(arr, left, j);
    }
    if(i<right){
        quickPart(arr, i, right);
    }
}

inline void quickSort(vector<SortKey>& arr){
    if(!arr.empty()){
        quickPart(arr, 0, (int)arr.size()-1);
    }
}

inline int binarySearch(const vector<int>& arr, int key){
    if(arr.empty()){
        return -1;
    }

    size_t i=0;
    size_t j=arr.size()-1;
    while(i<j){
        size_t m=i+(j-i)/2;
        if(key>arr[m]){
            i=m+1;
        }
        else{
            j=m;
        }
    }

    if(key==arr[i]){
        return (int)i;
    }
    return -1;
}

#endif
