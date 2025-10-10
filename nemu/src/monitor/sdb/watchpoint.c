/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;//watchpoint number
  struct watchpoint *next;
  char wpexpr[1024];
  word_t value;
  /* TODO: Add more members if necessary */

} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {//initialize the watch point
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
  //at first, set free_ at begin of the pool
}

//totally finished

/* TODO: Implement the functionality of watchpoint */

WP*newWp(){
  if(free_==NULL){
    Log("No more watchpoint available");
    assert(0);
  }
  WP*new=free_;
  free_=free_->next;
  new->next=head;
  head=new;
  return new;
  //above this line, we finish the setup, and head used for working, frre_ uesd for allocate
}

void free_wp(WP*wp){
  //yao zhu yi bu yao chu fa error
  //duo shi yong assert
  assert(wp);
  if(head==NULL){
    Log("No watchpoint available");
    printf("No using");
    return;
  }
  if(wp==head){
    head=head->next;
    wp->next=free_;
    free_=wp;
    return ;
  }
  else{
    WP*find_=head;
    while(find_->next!=wp){
      find_=find_->next;
      if(find_->next==NULL){
        Log("failure , no this point,error in watchpoint.c zhong de free function");
        return ;
      }
    }
    //zhao dao le
    find_->next=wp->next;
    wp->next=free_;
    free_=wp;
    return ;
  }
}

void add_watchp(char* exprr){
  WP*wp=newWp();
  bool succe=false;
  word_t value=expr(exprr,&succe);
  strcpy(wp->wpexpr,exprr);
  wp->value=value;
  if(!succe){
    Log("Invalid expression");
    free_wp(wp);
    return ;
  }
  Log("Add watchpoint: %s", wp->wpexpr);
  return ;
}

void delete_watchPoint(int index){
  assert(index>=0&&index<NR_WP);//obviously
  WP*cur=&wp_pool[index];
  free_wp(cur);
  Log("The %d watchpoint is deleted",index);
  return ;
}
void wp_display(){
  if(head==NULL){
    Log("No watchpoint available");
    return ;
  }
  WP*pr=head;
  while(pr){
    printf("WP NO    wpexpr    value\n");
    printf("%d    %s    %d\n",pr->NO,pr->wpexpr,pr->value);
    pr=pr->next;
  }
  return ;
}

bool wp_difftest(){
  WP*pr=head;
  if(pr==NULL)return false;
  while(pr!=NULL){
    bool succe=false;
    int temp=expr(pr->wpexpr,&succe);
    if(temp!=pr->value){
      Log("Watch Point %d has changed",pr->NO);
      Log("Old value: %d",pr->value);
      Log("New value: %d",temp);
      return true;
    }
    else pr=pr->next;
  }
  return false;
}