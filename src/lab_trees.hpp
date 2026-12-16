#ifndef LAB_TREES_HPP
#define LAB_TREES_HPP
#include "lab_common.hpp"

using namespace std;

class AVLTree{
    private:
    struct node{
        int data;
        node* left;
        node* right;
        int height;
        node(int val){
            data=val;
            left=right=NULL;
            height=1;
        }
    };

    node* root;
    size_t count;

    static int getheight(node* root){
        if(root==NULL){
            return 0;
        }
        return root->height;
    }
    static void update(node* root){
        root->height=1+larger(getheight(root->left),getheight(root->right));
    }
    static int getbalance(node* root){
        if(root==NULL){
            return 0;
        }
        return getheight(root->left)-getheight(root->right);
    }
    static node* rightrotate(node* y){
        node* x=y->left;
        node* T2=x->right;

        x->right=y;
        y->left=T2;

        update(y);
        update(x);
        return x;
    }
    static node* leftrotate(node* x){
        node* y=x->right;
        node* T2=y->left;

        y->left=x;
        x->right=T2;

        update(x);
        update(y);
        return y;
    }
    static node* rebalance(node* root){
        if(root==NULL){
            return root;
        }
        update(root);
        int bf=getbalance(root);

        // left left case
        if(bf>1 && getbalance(root->left)>=0){
            return rightrotate(root);
        }
        // right right case
        if(bf<-1 && getbalance(root->right)<=0){
            return leftrotate(root);
        }
        // left right case
        if(bf>1 && getbalance(root->left)<0){
            root->left=leftrotate(root->left);
            return rightrotate(root);
        }
        // right left case
        if(bf<-1 && getbalance(root->right)>0){
            root->right=rightrotate(root->right);
            return leftrotate(root);
        }
        return root;
    }

    node* insert(node* root,int val){
        if(root==NULL){
            node* temp=new node(val);
            count++;
            return temp;
        }
        if(val<root->data){
            root->left=insert(root->left,val);
        }
        else if(val>root->data){
            root->right=insert(root->right,val);
        }
        else{
            return root;
        }
        return rebalance(root);
    }

    static node* getInorderSuccessor(node* root){
        while(root!=NULL && root->left!=NULL){
            root=root->left;
        }
        return root;
    }

    node* remove(node* root,int val){
        if(root==NULL){
            return NULL;
        }
        if(val<root->data){
            root->left=remove(root->left,val);
        }
        else if(val>root->data){
            root->right=remove(root->right,val);
        }
        else{
            if(root->left==NULL){
                node* temp=root->right;
                delete root;
                count--;
                return temp;
            }
            else if(root->right==NULL){
                node* temp=root->left;
                delete root;
                count--;
                return temp;
            }

            node* IS=getInorderSuccessor(root->right);
            root->data=IS->data;
            root->right=remove(root->right,root->data);
        }
        return rebalance(root);
    }

    static void inorder(node* root,vector<int>& result){
        if(root==NULL){
            return;
        }
        inorder(root->left,result);
        result.push_back(root->data);
        inorder(root->right,result);
    }

    static void range(node* root,const int& low,const int& high,vector<int>& result){
        if(root==NULL){
            return;
        }
        if(low<root->data){
            range(root->left,low,high,result);
        }
        if(root->data>=low && root->data<=high){
            result.push_back(root->data);
        }
        if(root->data<high){
            range(root->right,low,high,result);
        }
    }

    static void destroy(node* root){
        if(root!=NULL){
            destroy(root->left);
            destroy(root->right);
            delete root;
        }
    }

    public:
    AVLTree(){
        root=NULL;
        count=0;
    }
    AVLTree(const AVLTree&)=delete;
    AVLTree& operator=(const AVLTree&)=delete;
    ~AVLTree(){
        destroy(root);
    }

    bool insert(const int& k){
        size_t before=count;
        root=insert(root,k);
        return count!=before;
    }

    bool erase(const int& k){
        size_t before=count;
        root=remove(root,k);
        return count!=before;
    }

    bool contains(const int& k) const{
        node* temp=root;
        while(temp!=NULL){
            if(k<temp->data){
                temp=temp->left;
            }
            else if(k>temp->data){
                temp=temp->right;
            }
            else{
                return true;
            }
        }
        return false;
    }
    int height() const{
        return getheight(root);
    }
    size_t size() const{
        return count;
    }
    vector<int> values() const{
        vector<int> result;
        inorder(root,result);
        return result;
    }
    vector<int> between(const int& low,const int& high) const{
        vector<int> result;
        if(low>high){
            return result;
        }
        range(root,low,high,result);
        return result;
    }
};

class BST{
    private:
    struct node{
        ScheduleKey data;
        node* left;
        node* right;
        int height;
        node(ScheduleKey val){
            data=val;
            left=right=NULL;
            height=1;
        }
    };

    node* root;
    size_t count;

    static int getheight(node* root){
        if(root==NULL){
            return 0;
        }
        return root->height;
    }
    static void update(node* root){
        root->height=1+larger(getheight(root->left), getheight(root->right));
    }

    node* insertSchedule(node* root, const ScheduleKey& val){
        if(root==NULL){
            node* temp=new node(val);
            count++;
            return temp;
        }
        if(earlierSchedule(val, root->data)){
            root->left=insertSchedule(root->left, val);
        }
        else if(earlierSchedule(root->data, val)){
            root->right=insertSchedule(root->right, val);
        }
        else{
            return root;
        }
        update(root);
        return root;
    }

    static node* getInorderSuccessor(node* root){
        while(root!=NULL && root->left!=NULL){
            root=root->left;
        }
        return root;
    }

    node* deleteSchedule(node* root, const ScheduleKey& val){
        if(root==NULL){
            return NULL;
        }
        if(earlierSchedule(val, root->data)){
            root->left=deleteSchedule(root->left, val);
        }
        else if(earlierSchedule(root->data, val)){
            root->right=deleteSchedule(root->right, val);
        }
        else{
            if(root->left==NULL){
                node* temp=root->right;
                delete root;
                count--;
                return temp;
            }
            else if(root->right==NULL){
                node* temp=root->left;
                delete root;
                count--;
                return temp;
            }

            node* IS=getInorderSuccessor(root->right);
            root->data=IS->data;
            root->right=deleteSchedule(root->right, root->data);
        }
        update(root);
        return root;
    }

    static void displayInorder(node* root, vector<ScheduleKey>& result){
        if(root==NULL){
            return;
        }
        displayInorder(root->left, result);
        result.push_back(root->data);
        displayInorder(root->right, result);
    }

    static void range(node* root, const ScheduleKey& low, const ScheduleKey& high, vector<ScheduleKey>& result){
        if(root==NULL){
            return;
        }
        if(earlierSchedule(low, root->data)){
            range(root->left, low, high, result);
        }
        if(!earlierSchedule(root->data, low) && !earlierSchedule(high, root->data)){
            result.push_back(root->data);
        }
        if(earlierSchedule(root->data, high)){
            range(root->right, low, high, result);
        }
    }

    static void destroy(node* root){
        if(root!=NULL){
            destroy(root->left);
            destroy(root->right);
            delete root;
        }
    }

    public:
    BST(){
        root=NULL;
        count=0;
    }
    BST(const BST&)=delete;
    BST& operator=(const BST&)=delete;
    ~BST(){
        destroy(root);
    }

    bool insert(const ScheduleKey& k){
        size_t before=count;
        root=insertSchedule(root, k);
        return count!=before;
    }

    bool erase(const ScheduleKey& k){
        size_t before=count;
        root=deleteSchedule(root, k);
        return count!=before;
    }

    bool contains(const ScheduleKey& k) const{
        node* temp=root;
        while(temp!=NULL){
            if(earlierSchedule(k, temp->data)){
                temp=temp->left;
            }
            else if(earlierSchedule(temp->data, k)){
                temp=temp->right;
            }
            else{
                return true;
            }
        }
        return false;
    }
    int height() const{
        return getheight(root);
    }
    size_t size() const{
        return count;
    }
    vector<ScheduleKey> values() const{
        vector<ScheduleKey> result;
        displayInorder(root, result);
        return result;
    }
    vector<ScheduleKey> between(const ScheduleKey& low, const ScheduleKey& high) const{
        vector<ScheduleKey> result;
        if(earlierSchedule(high, low)){
            return result;
        }
        range(root, low, high, result);
        return result;
    }
};

#endif
