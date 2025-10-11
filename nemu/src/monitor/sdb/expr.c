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

#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
extern word_t vaddr_read(vaddr_t addr, int len);
enum {
  TK_NOTYPE = 256, TK_EQ,
  DEC_NUM,HEX_NUM,NEQ,AND,OR,RIGHT_SHIFT,LEFT_SHIFT,NEG,REG,DEREF,
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {//we travel all possilble rules and add them to the array

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},         // plus
  {"==", TK_EQ},        // equal
  {"0x[0-9,a-f]+",HEX_NUM},//hex-number
  {"[0-9]+", DEC_NUM},  // decimal-number
  {"!=", NEQ},          // not equal
  {"&&", AND},           // and
  {"\\|\\|", OR},       // or
  {"<<", LEFT_SHIFT},    // left shift
  {">>", RIGHT_SHIFT},   // right shift
  {"\\(", '('},         // left parenthesis
  {"\\)", ')'},         // right parenthesi
  {"\\*",'*'},          // dereference
  {"\\$[a-z][a-z,0-9]+",REG},
  {"\\$[0]+",REG},
  {"\\/",'/'},
  {"\\%",'%'},
  {"\\-",'-'},
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[128];
} Token;



static Token tokens[1024] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;



static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */


         if(rules[i].token_type!=TK_NOTYPE){ 
          tokens[nr_token].type = rules[i].token_type;
          strncpy(tokens[nr_token].str, substr_start, substr_len);
          tokens[nr_token].str[substr_len] = '\0';
          nr_token ++;
         }
          

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  for(int i=0;i<nr_token;i++){
    if(tokens[i].type=='-'){
      if(i==0)tokens[i].type=NEG;
      else if(tokens[i-1].type!=HEX_NUM&&tokens[i-1].type!=DEC_NUM&&tokens[i-1].type!=REG&&tokens[i-1].type!=')'){
          tokens[i].type=NEG;
             
      }
    }

      if(tokens[i].type=='*'){
        if(i==0)tokens[i].type=DEREF;
        else if(tokens[i-1].type!=HEX_NUM&&tokens[i-1].type!=DEC_NUM&&tokens[i-1].type!=REG&&tokens[i-1].type!=')'){
            tokens[i].type=DEREF;
          }
        }
      }
  return true;
}




static bool check_parenthesis(int p,int q) {
  if(tokens[p].type!='('||tokens[q].type!=')'){
    return false;
  }

  if(p+1>=q)return false;

  int res=0;
  for(int point=p+1;point<=q-1;point++){
    if(tokens[point].type=='(')res++;
    if(tokens[point].type==')')res--;
    if(res<0)return false;
  }
  if(res==0)return true;
  return false;
}





int get_op(int p,int q){
  int index=q;
  int flag=0;
  int priority[10];
  memset(priority,0,sizeof(priority));
  while(index>=p){
    if(tokens[index].type=='(')flag++;
    else if(tokens[index].type==')')flag--;
    if(flag==0){
      if(tokens[index].type==AND||tokens[index].type==OR){priority[0]=index+1;return index;}
      else if(tokens[index].type==TK_EQ||tokens[index].type==NEQ)priority[1]=index+1;
      else if(tokens[index].type==LEFT_SHIFT||tokens[index].type==RIGHT_SHIFT)priority[2]=index+1;
      else if(tokens[index].type=='+'||tokens[index].type=='-')priority[3]=index+1;
      else if(tokens[index].type=='*'||tokens[index].type=='/'||tokens[index].type=='%')priority[4]=index+1;
      else if(tokens[index].type==NEG||tokens[index].type==DEREF)priority[5]=index+1;
    }
    index--;
  }
 index=p;
 flag=0;
  while(index<=q){
    if(tokens[index].type=='(')flag++;
    else if(tokens[index].type==')')flag--;
    if(flag==0){
      if(tokens[index].type==AND||tokens[index].type==OR){priority[0]=index+1;return index;}
      else if(tokens[index].type==TK_EQ||tokens[index].type==NEQ)priority[1]=index+1;
      else if(tokens[index].type==LEFT_SHIFT||tokens[index].type==RIGHT_SHIFT)priority[2]=index+1;
      else if(tokens[index].type=='+'||tokens[index].type=='-')priority[3]=index+1;
      else if(tokens[index].type=='*'||tokens[index].type=='/'||tokens[index].type=='%')priority[4]=index+1;
    }
    index++;
  }


  for(int i=0;i<6;i++){
    if(priority[i]>0)return priority[i]-1;
  }
  Log("OP cant be found");//assert(0);
  return 1;
}




/************************************/

word_t evalu(int p,int q){
  if(p>q){
    Log("Invalid Input");
    assert(0);
  }
  else if(p==q){
    int value=0;
    switch(tokens[p].type){
      case REG://add more code to deal with register
      bool f=false;
      word_t val= isa_reg_str2val(tokens[p].str,&f);
      if(!f){
        Log("Invalid register");
        return 0;
      }
      return val;
      break;
      case DEC_NUM:sscanf(tokens[p].str,"%d",&value);return value;break;
      case HEX_NUM:sscanf(tokens[p].str,"%x",&value);return value;break;
      default:Log("Shoule be a number");return 0;//shoould be a number
      
      break;
    }
  }

  else if(check_parenthesis(p,q))return evalu(p+1,q-1);

  else{
    int op=get_op(p,q);
    switch(tokens[op].type){
      case NEG:return -evalu(op+1,q);break;
      case DEREF:
      word_t ad=evalu(op+1,q);
      //if(ad>=0x80000000&&ad<=0x87ffffff)
      return vaddr_read(ad,4);
      //return -1;
      break;
      default:break;
  }
  int value1=evalu(p,op-1);
  int value2=evalu(op+1,q);
  switch(tokens[op].type){
    case '+':return value1+value2;break;
    case '-':return value1-value2;break;
    case '*':return value1*value2;break;
    case '/':
    if(value2==0){Log("Divide by zero");return 0;}
    return value1/value2;break;
    case '%':
    if(value2==0){Log("Invalid Modulies");return 0;}
    return value1%value2;break;
    case LEFT_SHIFT:return value1<<value2;break;
    case RIGHT_SHIFT:return value1>>value2;break;
    case AND:return value1&&value2;break;
    case OR:return value1||value2;break;
    case TK_EQ:return value1==value2;break;
    case NEQ:return value1!=value2;break;
    default:Log("Invalid operator");//assert(0);
    break;
   }
  }
  return 0;
}




word_t expr(char *e, bool *success) {
  memset(tokens,0,sizeof(tokens));
  if (!make_token(e)) {
    Log("Expression wrong!");
    *success = false;
    return 0;
    return 0;
  }
  word_t result=0;
  result=evalu(0,nr_token-1);
  *success=true;
  return result;
}
