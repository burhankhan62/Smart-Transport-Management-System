#ifndef LAB_LISTS_HPP
#define LAB_LISTS_HPP
#include "lab_common.hpp"

using namespace std;

class BookingList{
    private:
    struct node{
        Booking data;
        node* next;
    };
    node* head;
    node* tail;
    size_t count;

    public:
    BookingList(){
        head=NULL;
        tail=NULL;
        count=0;
    }
    BookingList(const BookingList&)=delete;
    BookingList& operator=(const BookingList&)=delete;

    ~BookingList(){
        clear();
    }
    Booking* append(Booking val){
        node* temp=new node;
        temp->data=val;
        temp->next=NULL;

        if(head==NULL){
            head=temp;
            tail=temp;
        }
        else{
            tail->next=temp;
            tail=tail->next;
        }
        count++;
        return &temp->data;
    }
    Booking popFront(){
        if(head==NULL){
            return Booking();
        }
        node* temp=head;
        Booking val=temp->data;
        head=head->next;
        if(head==NULL){
            tail=NULL;
        }
        delete temp;
        count--;
        return val;
    }
    bool eraseFirst(Booking val){
        node* temp=head;
        node* prev=NULL;

        while(temp!=NULL && temp->data.id!=val.id){
            prev=temp;
            temp=temp->next;
        }
        if(temp==NULL){
            return false;
        }
        if(temp==head){
            head=head->next;
        }
        else{
            prev->next=temp->next;
        }
        if(temp==tail){
            tail=prev;
        }
        delete temp;
        count--;
        return true;
    }
    vector<Booking> values() const{
        vector<Booking> result;
        node* temp=head;
        while(temp!=NULL){
            result.push_back(temp->data);
            temp=temp->next;
        }
        return result;
    }
    Booking front() const{
        if(head==NULL){
            return Booking();
        }
        return head->data;
    }
    bool empty() const{
        return head==NULL;
    }
    size_t size() const{
        return count;
    }
    void clear(){
        while(head!=NULL){
            node* temp=head;
            head=head->next;
            delete temp;
        }
        tail=NULL;
        count=0;
    }
};

class DoublyList{
    private:
    struct node{
        int data;
        node* next;
        node* prev;
    };
    node* head;
    node* tail;

    public:
    DoublyList(){
        head=NULL;
        tail=NULL;
    }
    DoublyList(const DoublyList&)=delete;
    DoublyList& operator=(const DoublyList&)=delete;

    ~DoublyList(){
        while(head!=NULL){
            node* temp=head;
            head=head->next;
            delete temp;
        }
    }
    void append(int val){
        node* temp=new node;
        temp->data=val;
        temp->next=NULL;
        temp->prev=NULL;

        if(head==NULL){
            head=temp;
            tail=temp;
        }
        else{
            temp->prev=tail;
            tail->next=temp;
            tail=tail->next;
        }
    }
    vector<int> values(bool reverse) const{
        vector<int> result;
        node* temp=head;
        if(reverse){
            temp=tail;
        }
        while(temp!=NULL){
            result.push_back(temp->data);
            if(reverse){
                temp=temp->prev;
            }
            else{
                temp=temp->next;
            }
        }
        return result;
    }
};

class CircularList{
    private:
    struct node{
        int data;
        node* next;
    };
    node* current;
    node* tail;

    public:
    CircularList(){
        current=NULL;
        tail=NULL;
    }
    CircularList(const CircularList&)=delete;
    CircularList& operator=(const CircularList&)=delete;

    ~CircularList(){
        clear();
    }
    void append(int val){
        node* temp=new node;
        temp->data=val;

        if(tail==NULL){
            temp->next=temp;
            current=temp;
        }
        else{
            temp->next=tail->next;
            tail->next=temp;
        }
        tail=temp;
    }
    bool empty() const{
        return tail==NULL;
    }
    int get() const{
        if(current==NULL){
            return 0;
        }
        return current->data;
    }
    int next(){
        if(current==NULL){
            return 0;
        }
        current=current->next;
        return current->data;
    }
    vector<int> values() const{
        vector<int> result;
        if(tail==NULL){
            return result;
        }
        node* temp=tail->next;
        do{
            result.push_back(temp->data);
            temp=temp->next;
        }while(temp!=tail->next);
        return result;
    }
    void clear(){
        if(tail==NULL){
            return;
        }
        current=tail->next;
        tail->next=NULL; // break the loop
        while(current!=NULL){
            node* temp=current;
            current=current->next;
            delete temp;
        }
        tail=NULL;
    }
};

#endif
