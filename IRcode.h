#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>

/* ****************预处理 ********************/
#define tmax 100
#define al 10
#define nmax 5
#define tvmax 500
#define norw 13
#define IRmax 500
#define levmax 10

FILE* fin;
FILE* fout;
void init();

/* ****************词法分析 ********************/
enum tokenkind {
    errtoken,       endfile,        id,             num,            letter,
    addtoken,       subtoken,       multoken,       divtoken,       ltctoken,
    gtctoken,       eqctoken,       comma,          semicolon,      lparen,
    rparen,         lbrace,         rbrace,         quote,          becomes,
    lbracktoken,    rbracktoken,    colontoken,
    dotoken,        whiletoken,     iftoken,        elsetoken,      thentoken,
    chartoken,      booltoken,      inttoken,       falsetoken,     truetoken,
    rettoken,       writetoken,     readtoken,
};

struct tokenstruct {
    enum tokenkind kind;
    union {
        char idname[al+1];
        int numval;
        char ch;
    } val;
};

extern struct tokenstruct token;
extern int numval;

int lookup(char *idname);
bool isdigit(char c);
bool isalpha(char c);
void gettoken();

extern char reservedword[norw][al];
extern enum tokenkind wkind[norw];
extern enum tokenkind skind[256];

/* ***************符号表****** ********************** */
enum idform { var, proc, fun, array };
enum datatype { nul, inttype, chartype, booltype };

struct tablestruct {
   char name[al];
   enum idform form;
   enum datatype type;
   int level;
   int address;
   int low;
   int high;
};

extern int tx;
extern struct tablestruct table[tmax];

void enter(enum idform f, enum datatype tk, int lev, int* tx, int* off);
void printtable(int lev, int stx, int endtx);
int found(const char *idt, int tx);

/* ***************中间代码生成********************** */
struct addrRecord; // 前向声明

enum addr_kind { labelkind, constkind, varkind, tempkind, aindexedkind }; // [FIX] 新增 aindexedkind

struct addrRecord {
   enum addr_kind addrkind;
   int level;
   union {
      int value;
      char c;
      bool b;
      struct { // [FIX] 用于索引访问的新结构
          struct addrRecord *base;
          struct addrRecord *offset;
      } a_indexed;
   } constant;
   char name[al];
   enum datatype type;
};

enum IRcode_name { ADD, SUB, MUL, DIV, LAB, EQC, LTC, GTC, ASS, JPC, JUMP, CALL, ENTRY, MENTRY, RET, READ, WRITE, LOAD, STORE };

struct IRCodeR {
    enum IRcode_name IRcodename;
    struct addrRecord *addr1;
    struct addrRecord *addr2;
    struct addrRecord *addr3;
};

extern int NextIR;
extern struct IRCodeR IRcode[IRmax];

/* ***************临时变量********************** */
extern int tempsize;
extern int tempnum;
struct addrRecord *NewTemp(enum datatype tk);

/* ***************标号********************* */
int NewLabel();
extern int label;
struct addrRecord *addrLabel(int lable);

/* ***************其他语句处理********************** */
void program();
int block(int lev, int* tx, int* off);
struct addrRecord *addrconst(enum datatype tk);
struct addrRecord *addrvar(int lev, int off, enum datatype tk);
int typematch(struct addrRecord *addr1, struct addrRecord *addr2);
void vardef(enum datatype tk, int lev, int* tx, int* off);
void decls(int lev, int* tx, int* off);
struct addrRecord *bexpr(int* ptx, int lev);
struct addrRecord *expr(int* ptx, int lev);
struct addrRecord *term(int* ptx, int lev);
struct addrRecord *factor(int* ptx, int lev);
struct addrRecord* variable(int* tx, int lev);
int stmts(int lev, int* tx, int* off);
int stmt(int lev, int* tx, int* off);
int CALLstmt(int i);
int ASSstmt(int lev, int* tx);
int IFstmt(int lev, int* tx, int* off);
int RETstmt(int lev, int* tx, int* off);
int DOWHILEstmt(int lev, int* tx, int* off);
int READstmt(int lev, int* tx, int* off);
int WRITEstmt(int lev, int* tx, int* off);

/*中间代码生成和显示*/
void genIR(enum IRcode_name, struct addrRecord *ad1, struct addrRecord *ad2, struct addrRecord *ad3);
void PrintIRName(enum IRcode_name cname);
void Printarg(struct addrRecord *addr);
void PrintOneIR(int i);
void PrintIR();
void Printaddr(struct addrRecord *addr);

/*中间代码优化*/
void IRoptimal(int n);
void constMerge(int i);

/* ***************错误处理********************** */
extern int err;
void error(const char * message);