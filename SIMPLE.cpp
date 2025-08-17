#include "IRcode.h"
#include "objectcode.h"

struct tokenstruct token;
int numval;
char reservedword[norw][al];
enum tokenkind wkind[norw];
enum tokenkind skind[256];
int tx;
struct tablestruct table[tmax];
int NextIR;
struct IRCodeR IRcode[IRmax];
int tempsize;
int tempnum;
int label;
int err;

/*****************************************************************************/
// 函数名  main
// 功  能  翻译分析的入口
// 说  明  文件的处理，进入翻译的过程
/*****************************************************************************/
 int main()
{
    char filename[20];
    bool listIR,listobj,run,opt;

	//int tx=0;
	printf("Please enter the file name for analysis:");
	gets(filename);
	fin=fopen(filename,"r");
	if(fin==NULL)
	{
		printf("Cannot open file.\n");
		exit(0);
	}
    else
    {
        printf("List intermediate code?(Y/N)");   // 是否输出中间代码
		scanf("%s", filename);
		listIR = (filename[0]=='y' || filename[0]=='Y');

		printf("List object code?(Y/N)");   //是否输出虚拟机代码
		scanf("%s", filename);
		listobj = (filename[0]=='y' || filename[0]=='Y');

        printf("Optimize the intermediate code?(Y/N)");   //是否进行优化并输出优化的中间代码
		scanf("%s", filename);
		opt = (filename[0]=='y' || filename[0]=='Y');

        printf("Run object code?(Y/N)");   // 是否运行虚拟机代码
		scanf("%s", filename);
		run = (filename[0]=='y' || filename[0]=='Y');

        init();                         //初始化

        gettoken();                     //读第一个单词
        program();                      // 第一遍扫描，词法分析、语法分析、语义分析、中间代码生成


        if (listIR)
        {
            printf("intermediate code:\n");
            PrintIR();
        }


      /* if (opt)                           // 可选的第二遍扫描，简单的中间代码优化

        {
            printf("optimal intermediate code:\n");
            IRoptimal(NextIR-1);
            PrintIR();
        }*/

        objcode(NextIR-1);                 //第二遍扫描，由中间代码生成目标代码


        if (listobj)
        {
            printf("object code:\n");
            PrintObject();
        }
        if (run)
            vm();                  //执行程序
        fclose(fin);
        fclose(fout);
    }
	return 0;
}


/*****************************************************************************/
// 函数名  init
// 功  能  初始化
// 说  明
/*****************************************************************************/
void init()
{
	int i;

	//设置单字符符号
	for (i=0; i<=255; i++)
	{
		skind[i] = errtoken;            //不正确的单字符符号为errtoken，先预置初值errtoken
	}
	skind['+'] = addtoken;
	skind['*'] = multoken;
    skind['-'] = subtoken;
	skind['/'] = divtoken;
	skind['>'] = gtctoken;
	skind['<'] = ltctoken;
	skind['('] = lparen;
	skind[')'] = rparen;
	skind['{'] = lbrace;
	skind['}'] = rbrace;
	//skind['\''] = quote;
	skind['='] = eqctoken;
	skind[','] = comma;
	skind[';'] = semicolon;
    skind['['] = lbracktoken;
    skind[']'] = rbracktoken;
    skind[':'] = colontoken;

	//设置保留字名字 */
	strcpy(&(reservedword[0][0]), "bool");
	strcpy(&(reservedword[1][0]), "char");
	strcpy(&(reservedword[2][0]), "else");
	strcpy(&(reservedword[3][0]), "do");
	strcpy(&(reservedword[4][0]), "false");
	strcpy(&(reservedword[5][0]), "if");
	strcpy(&(reservedword[6][0]), "int");
	strcpy(&(reservedword[7][0]), "read");
	strcpy(&(reservedword[8][0]), "return");
	strcpy(&(reservedword[9][0]), "then");
	strcpy(&(reservedword[10][0]), "true");
	strcpy(&(reservedword[11][0]), "while");
	strcpy(&(reservedword[12][0]), "write");



	//设置保留字符号 */
	wkind[0] = booltoken;
	wkind[1] = chartoken;
	wkind[2] = elsetoken;
	wkind[3] = dotoken;
	wkind[4] = falsetoken;
	wkind[5] = iftoken;
	wkind[6] = inttoken;
	wkind[7] = readtoken;
	wkind[8] = rettoken;
	wkind[9] = thentoken;
	wkind[10] = truetoken;
	wkind[11] = whiletoken;
    wkind[12] = writetoken;

	tx=0;                        //表指针初值
	NextIR=0;                    //中间代码指令计数器
	//label = 0;                 //标号计数器
	err = 0;                     //错误计数器


}

/*****************************************************************************/
// 函数名  gettoken
// 功  能  词法分析，获取一个符号
// 说  明  读一个单词，并输出单词的类型和值
/*****************************************************************************/
void gettoken()
{
	int i,k;
	char c,ch;
	char a[al+1];                           // 临时符号, 多出的一个字节用于存放0

	ch=fgetc(fin);

	if (ch==EOF) {token.kind=endfile; return;}             //文件结束

	while (ch==' ' || ch==10 || ch==13 || ch==9)   // 忽略空格、换行、回车和TAB
		ch=fgetc(fin);

	if (isalpha(ch))
	{                                   // 名字或保留字以a..z开头
		k = 0;
		do
		{
			if(k<al)                              // 符号的最大长度为al ，超长就截尾处理
			{
				a[k] = ch;
				k++;
			}
			ch=fgetc(fin);
		} while (isalpha(ch)||isdigit(ch));
		fseek(fin,-1,1);

		a[k] = 0;
		strcpy(token.val.idname,a);

		i=lookup(a);
        if(i==-1)                   //是识别标识符或保留关键字
            token.kind= id;        //是标识符
        else token.kind= wkind[i];       //是关键字
	}
    else if (isdigit(ch))    //检测是否为数字：以0..9开头
    {
        k = 0;
        numval = 0;// 第一遍扫描，词法分枀
        token.kind = num;
        do {
				numval = 10*numval + ch - '0';
				k++;
				ch=fgetc(fin);
        } while (isdigit(ch));  // 获取数字的值
        token.val.numval=numval;
            //	k--;
        if (k > nmax)	error("lex：Integer exceeds the maximum number of digits");
        fseek(fin,-1,1);
    }
    else if  (ch == '=') // 检测赋值符号 */
    {
        ch=fgetc(fin);
        if (ch == '=')
        {
            token.kind = eqctoken;
        }
        else
        {
            token.kind = becomes;
            fseek(fin,-1,1);
        }
    }
    else if  (ch == '\'')       //检测字符常量 */
    {
        ch=fgetc(fin);
        c=ch;
        ch=fgetc(fin);
        if  (ch == '\'')
        {
            if (c>=32 && c<=126)
            {
                token.kind = letter;
                token.val.ch=c;
            }
            else
            {
                error("lex：Illegal character constant");    //fseek(fin,-1,1);
                token.kind=errtoken;
            }
        }
        else//没有看到匹配的单引号
        {
            error("lex：Single quotation marks do not match");
            token.kind=errtoken;
            fseek(fin,-1,1);
            fseek(fin,-1,1);
        }
    }
    else
        token.kind = skind[ch];     /* 当符号不满足上述条件时，全部按照单字符符号处理 */
 }

/*****************************************************************************/
// 函数名  lookup
// 功  能  判断字符串是否是关键字
// 说  明
/*****************************************************************************/
int lookup(char *idname)
{
    int i;
    i = norw;
    for(i=norw;i>=0;i--)
        if(strcmp(idname,reservedword[i])==0) return i;   //以idname字符串查保留字表，若查到返回保留字类别码
	return -1;                                             //idname不是保留字，返回-1
}

/*****************************************************************************/
// 函数名  isalpha
// 功  能  判断是否是字母
// 说  明
/*****************************************************************************/
bool isalpha(char c)
{ //判断接收字符是否为字母
if((c>='a'&&c<='z')||(c>='A'&&c<='Z'))return 1;
   else return 0;

}

/*****************************************************************************/
// 函数名  isdigit
// 功  能  判断是否是数字
// 说  明
/*****************************************************************************/
bool isdigit(char c)
{//判断接收字符是否为数字
if(c>='0'&&c<='9')return 1;
   else return 0;
}


/*****************************************************************************/
// 函数名  PrintIR
// 功  能  打印中间代码序列
// 说  明
/*****************************************************************************/
void  PrintIR()
{   int i = 0;
	while (i!=NextIR)
	{ printf("[%d]  ",i);
	  PrintOneIR(i);
	  printf("\n");
	  i++;
	}
}

/*****************************************************************************/
// 函数名  PrintOneIR
// 功  能  打印一条中间代码
// 说  明
/*****************************************************************************/
void PrintOneIR(int i)
{
    printf("(");
    PrintIRName(IRcode[i].IRcodename);
	printf(",");
	if (IRcode[i].addr1!=NULL)
		{Printaddr(IRcode[i].addr1);printf(",");}
		else printf("-,");
	if (IRcode[i].addr2!=NULL)
		{Printaddr(IRcode[i].addr2);printf(",");}
		else printf("-,");// 第一遍扫描，词法分析、语法分析、语义分析、中间代码生成

	if (IRcode[i].addr3!=NULL)
		{Printaddr(IRcode[i].addr3);}
		else printf("-");
    printf(")");
}

/*****************************************************************************/
// 函数名  PrintIRName
// 功  能  打印代码的类别
// 说  明  由函数PrintOneIR调用
/*****************************************************************************/
void  PrintIRName(enum IRcode_name cname)
{
  switch(cname)
  {	case	ADD:		printf("ADD");     break;
    case	SUB:        printf("SUB");     break;
	case	MUL:        printf("MUL");     break;
	case	DIV:		printf("DIV");     break;
	case	EQC:		printf("EQC");     break;
	case	LTC:		printf("LTC");     break;
	case	GTC:		printf("GTC");     break;
	case	ASS:		printf("ASS");     break;
	case    LAB:		printf("LAB");      break;
	case    JPC:		printf("JPC");     break;
	case    JUMP:		printf("JUMP");    break;
	case    RET:		printf("RET");    break;
	case    CALL:		printf("CALL");    break;
	case    ENTRY:		printf("ENTRY");    break;
	case    MENTRY:		printf("MENTRY");    break;
	case    READ:		printf("READ");    break;
	case    WRITE:		printf("WRITE");    break;
    case    LOAD:       printf("LOAD");    break; // [NEW]
    case    STORE:      printf("STORE");   break; // [NEW]
    default:  break;
  }
}

/*****************************************************************************/
// 函数名  Printaddr
// 功  能  打印ARG结构的内容
// 说  明
/*****************************************************************************/
void Printaddr(struct addrRecord  *addr)
{
	if (addr == NULL) { printf("null"); return; }
	switch(addr->addrkind)
	{
        case  labelkind : printf("L%d",addr->constant.value); break;
        case  constkind :
            {
                if (addr->type==inttype) {printf("%d",addr->constant.value);   }
                else if (addr->type==chartype) printf("\'%c\'",addr->constant.c);
                else if (addr->type==booltype)  printf("%d",addr->constant.b);
                break;
            }
        case  tempkind:   printf("T%d",addr->constant.value); break;
        case  varkind:    printf("%s",addr->name); break;
        case  aindexedkind: // [NEW]
            printf("idx(");
            Printaddr(addr->constant.a_indexed.base);
            printf(",");
            Printaddr(addr->constant.a_indexed.offset);
            printf(")");
            break;
        default:  break;
	}
}


/*****************************************************************************/
// 函数名  program
// 功  能  开始处理程序
// 说  明
/*****************************************************************************/
void program()
{
    int i,t;
    int lev=0;       //最外层为0层
    int tx=0;        //符号表开始
    int tx0;         //当前符号表中已经保存了的符号指针
	int off;
    int NIR1;
    struct addrRecord *mainlab,*temp1,*plab,*temp2;


	t=NewLabel();
	mainlab=addrLabel(t);                //主程序入口标号
    genIR(JUMP,NULL,NULL,mainlab);       //跳转到主程序入口

	while (token.kind==id)
    {

        temp1=addrconst(inttype);
        NIR1=NextIR;

        if(strcmp(token.val.idname, "main")==0)     //当前的单词是否是main
        {
            i=found("main",tx);             //main 是否已经登记过符号表
            if(i != 0)
            {
                error("sem:The main function is duplicated!");
            }
            else
            {
                enter(proc,nul, lev, &tx, &off); // 将函数名填写到名字表中，地址之后需要修改
                table[tx].address=mainlab->constant.value;       //修改函数的入口标号
                genIR(MENTRY,NULL,temp1,mainlab);                //生成主程序的入口指令
            }
        }
        else   //不是main过程
        {
            i=found("main",tx);             //main 是否已经登记过符号表
            if(i != 0)
            {
                error("sem:The main function should be the last one!");
            }

            i=found(token.val.idname,tx);
            if(i != 0 && table[i].level==lev )
            {
                error("sem:Duplicate declaration of same name identifier");
            }
            else
            {

                t=NewLabel();
                plab=addrLabel(t);
                enter(proc,nul, lev, &tx, &off); // 将函数名填写到名字表中，地址之后需要修改
                table[tx].address=t;
                genIR(ENTRY,NULL,temp1,plab);                           //生成开辟空间的指令
            }

        }

        printtable(lev,tx,tx);     //打印符号表
        gettoken();

        if(token.kind==lparen)
        {
            gettoken();
        }
        else
        {
                error("syn:Missing left bracket");
        }
        if(token.kind==rparen)
        {
            gettoken();
        }
        else
        {
            error("syn:Missing right bracket");
        }

        off=0;               //函数内部的变量分配的起始地址
        tx0=tx;              //记录即将进入的作用域在符号表的开始位置，为退出作用域做好准备
        tempnum=1;          //每个过程重新分配临时变量,可以优化为每个语句重新分配
        tempsize=0;
        block(lev+1, &tx,&off);  //进入函数内部声明的处理，层加1
        tx=tx0;             //  释放嵌套内层块符号在符号表中的空间

        IRcode[NIR1].addr2->constant.value=off;                  //对ENTRY指令进行回填，将要开辟的空间大小填入指令

        //记录临时变量的空间
        temp2=addrconst(inttype);
        IRcode[NIR1].addr1=temp2;
        IRcode[NIR1].addr1->constant.value=tempsize;

    }

    i=found("main",tx);
    if(i == 0)
    {
                error("sem:There is no main function!");
    }
}


/*****************************************************************************/
// 函数名  block
// 功  能  分析一个block
// 说  明  lev:当前块所在层
//         tx:名字表当前尾指针
/*****************************************************************************/
int block( int lev,int *tx,int *off)
{

	if (lev > levmax)
	{
		error("sem:Too many nested layers");
	}

    if (token.kind==lbrace)
	{
		gettoken();
	}
	else
    {
        error("syn:Missing left curly bracket");
    }

	decls(lev,tx,off);      //处理声明
    stmts(lev,tx,off);      //处理语句

    // if(lev==1)
    //      RETstmt(lev, tx,off);     //return语句每个过程有且仅有一个；

    if (token.kind!=rbrace)
	{
		error("syn:Missing right curly bracket");
	}
	else gettoken();
	return 0;
}

/*****************************************************************************/
// 函数名  printtable
// 功  能  输出table中从stx到endtx的符号
// 说  明  lev:当前块所在层
/*****************************************************************************/
void printtable( int lev,int stx,int endtx)
{
    int i;
    printf("the identifiers in block %d:\n",lev);
    for (i=stx; i<=(endtx); i++)       //输出符号表
    {
        if (i == 0 && stx == 0) continue; // Skip dummy table[0]
        printf("%s ",table[i].name);

        if(table[i].type==inttype)
            printf("type=int  ");
        else if(table[i].type==chartype)
            printf("type=char ");
        else if(table[i].type==booltype)
            printf("type=bool ");
        else if(table[i].type==nul)
            printf("type=    ");

        if(table[i].form==fun)
            printf("form=funtion ");
        else if(table[i].form==proc)
            printf("form=procedure ");
        else if(table[i].form==var)
            printf("form=variable ");
        else if(table[i].form==array) // [NEW]
            printf("form=array[%d:%d] ", table[i].low, table[i].high);

        printf(" lev=%d ",table[i].level);
        printf("address=%d \n", table[i].address);
    }
    printf("-------------- \n");
}

/*****************************************************************************/
// 函数名  decls
// 功  能  声明的语法语义分析
// 说  明  lev:当前块所在层
//         tx:名字表当前尾指针
//         off: 现在已经分配了的偏移
/*****************************************************************************/

void decls(int lev,int * tx,int * off)
{

	enum datatype tk;      // 当前声明的数据类型
	int tx0;
	tx0=(*tx)+1;            // 这一层声明的符号在table中的起始点

	while(token.kind==inttoken || token.kind == booltoken || token.kind == chartoken)
    {

        if(token.kind==inttoken) tk=inttype;
            else if (token.kind==booltoken) tk=booltype;
                else if (token.kind==chartoken) tk=chartype;

        gettoken();
        vardef(tk,lev, tx, off);   //tx和off会被vardecls改变

        while (token.kind == comma)
        {
            gettoken();
            vardef(tk, lev, tx,off);
        }

        if (token.kind == semicolon)
        {
            gettoken();
        }
        else
        {
				error("syn:Declaration missing semicolon");
        }

    }
    printtable(lev,tx0,(*tx));
}


/*****************************************************************************/
// 函数名  vardef
// 功  能  vardef 变量声明的语法语义分析
// 说  明  lev:当前块所在层
//         tx:名字表当前尾指针
//        off: 现在已经分配了的偏移
/*****************************************************************************/

void vardef(enum datatype tk, int lev, int *tx, int *off)
{
    char id_name[al+1];
    if (token.kind != id) {
        error("syn: The variable declaration should be followed by an identifier");
        return;
    }
    
    strcpy(id_name, token.val.idname);
    gettoken(); // consume id

    if (token.kind == lbracktoken) // Array declaration
    {
        gettoken(); // consume '['
        if (token.kind != num) { error("syn: Array lower bound must be a number"); return; }
        int low = token.val.numval;
        gettoken(); // consume num

        if (token.kind != colontoken) { error("syn: Missing ':' in array declaration"); return; }
        gettoken(); // consume ':'

        if (token.kind != num) { error("syn: Array upper bound must be a number"); return; }
        int high = token.val.numval;
        gettoken(); // consume num

        if (token.kind != rbracktoken) { error("syn: Missing ']' in array declaration"); return; }
        gettoken(); // consume ']'

        if (low > high) { error("sem: Array lower bound cannot be greater than upper bound"); }
        
        strcpy(token.val.idname, id_name);
        enter(array, tk, lev, tx, off);
        table[*tx].low = low;
        table[*tx].high = high;

        int element_size = (tk == inttype) ? 2 : 1;
        int element_count = high - low + 1;
        if (element_count > 0) {
            (*off) += (element_count - 1) * element_size;
        }
    }
    else // Simple variable declaration
    {
        strcpy(token.val.idname, id_name);
        enter(var, tk, lev, tx, off);
    }
}

/*****************************************************************************/
// 函数名  enter
// 功  能  登记符号表
// 说  明  查询当前符号是否存在符号表中，若没有则登记
//         有，则报错
/*****************************************************************************/
void enter(enum idform f, enum datatype tk,int lev,int * tx,int * off)
{
	int i;
	i=found(token.val.idname,*tx);
	if(i != 0 && table[i].level==lev )
    {
        error("sem:Duplicate declaration of same name identifier");
    }
    (*tx)++;
	if ((*tx) > tmax)
    {
		error(" sem:Symbol table out of bounds ");
		return;
	}
	strcpy(table[(*tx)].name, token.val.idname); //全局变量id中已存有当前符号的名字
	table[(*tx)].form = f;         //符号类型，如果划分变量和过程名
	table[(*tx)].type = tk;         //符号类型
	table[(*tx)].level = lev;       //所在块
	table[(*tx)].address = (*off);   //变量的地址，整数2个空间
    table[*tx].low = 0;  // [NEW] 默认初始化
    table[*tx].high = 0; // [NEW] 默认初始化

	if (f != proc && f != fun) { // Procs/funcs don't take space in the local frame this way
        if (tk == inttype) (*off) = (*off) + 2;
        else if (tk == booltype || tk == chartype) (*off) = (*off) + 1;
    }
    //else if(tk==funkind)
       // table[(*tx)].address =-1;      //仅仅为了避免打印出来的函数地址错觉，以-1显示
}


/*****************************************************************************/
// 函数名   found
// 功  能  在符号表中查找的指定名字
// 说  明  tx是目前符号已经登记的位置
/*****************************************************************************/
int found(const char* idt,int tx)
{
	int i;
	                //table[0]是留出来的
	strcpy(table[0].name, idt);
	i = tx;
	while (strcmp(table[i].name, idt) != 0)
	{
		i--;
	}
	return i;
}

/*****************************************************************************/
// 函数名  addrvar
// 功  能  对于给定的变量产生相应的ARG结构
// 说  明  变量的名字通过全局变量id传递
/*****************************************************************************/

struct addrRecord  *addrvar(int lev,int off,enum datatype tk)
{
	struct addrRecord  *addr = (addrRecord *)malloc(sizeof(addrRecord));
	/*填写变量ARG结构的内容*/

	addr->level=lev;
    addr->addrkind = varkind ;
	strcpy(addr->name,token.val.idname);
	addr->type=tk;
	addr->constant.value=off;
    return  (addr);
}

/*****************************************************************************/
// 函数名  NewLabel
// 功  能  产生一个新的标号值
// 说  明  通过全局变量Label加1，产生新的标号值
/*****************************************************************************/
int  NewLabel()
{  label++;
   return (label);
}

/*****************************************************************************/
// 函数名  NewTemp
// 功  能  产生一个新的临时变量的ARG结构
// 说  明  临时变量的类型通过参数指定
/*****************************************************************************/

struct addrRecord *NewTemp (enum datatype tk )
{
   struct addrRecord  *new_temp=(addrRecord *)malloc(sizeof(addrRecord)) ;
   /*填写临时变量的ARG内容*/

   new_temp->addrkind =tempkind ;
   new_temp->constant.value=tempnum;      // 临时变量编号
   new_temp->type=tk;
   tempnum++;

   //临时变量空间计算
   if (tk==inttype)
        tempsize=tempsize+2;
    else if (tk==booltype ||tk==chartype )
        tempsize=tempsize+1;

   return (new_temp);
}


/*****************************************************************************/
// 函数名  addrLabel
// 功  能  对于给定的标号产生相应的ARG结构
// 说  明  标号没有类型，
/*****************************************************************************/
struct addrRecord *addrLabel(int  i )
{  struct addrRecord  *addr = (addrRecord *) malloc (sizeof(addrRecord));
   addr->addrkind = labelkind ;
   addr->constant.value =i;
   return (addr);
}

/*****************************************************************************/
// 函数名  addrconst
// 功  能  对于给定的常量产生相应的ARG结构
// 说  明  常量没有偏移地址,但是有类型
/*****************************************************************************/
struct addrRecord  *addrconst(enum datatype tk)
{
  addrRecord  *addr = (addrRecord *) malloc (sizeof(addrRecord));
  addr->addrkind = constkind ;
  addr->type=tk;

  return (addr);
}



/*****************************************************************************/
// 函数名   genIR
// 功  能  生成一条中间代码生成
// 说  明  指定四元式的四个单元
/*****************************************************************************/

void genIR(enum IRcode_name cname, struct addrRecord *ad1 , struct addrRecord *ad2,struct addrRecord *ad3)
{
    if (NextIR >= IRmax)
	{
		error("sem:program size too large"); /* 程序过长 */
    }
     else
     {
        IRcode[NextIR].IRcodename = cname ;
        IRcode[NextIR].addr1 = ad1;
        IRcode[NextIR].addr2 = ad2;
        IRcode[NextIR].addr3 = ad3;
        NextIR++;
      };
}

/*****************************************************************************/
// 函数名  stmts
// 功  能  stmts 语法语义分析
// 说  明  stmts--> {stmt}
/*****************************************************************************/

int stmts(int lev,int *tx,int *off)
{
    int tx0;
	int off0;
	int psize;

    tx0=(*tx);              //记录本层在符号表中开始的位置
    off0=(*off);             //记录本层在活动记录中开始的位置
    psize=off0;              //平行block的空间大小

	while (token.kind == id || token.kind ==iftoken ||token.kind ==lbrace||token.kind ==readtoken||token.kind ==writetoken || token.kind == dotoken || token.kind == rettoken)
	{
        if (token.kind == lbrace)  //  block的特殊性
	    {
	        (*tx)=tx0;             //平行block在分配空间时，以及在存储符号表时共享空间，所以从相同的位置开始分配
            (*off)=off0;           //平行block在分配空间时，在活动记录中从相同的位置开始分配
            stmt(lev,tx,off);
            (*tx)=tx0;             //  释放嵌套内层块符号在符号表中的空间
            //(*off)=off0;          //加上之后退出block，当前block的变量空间被清空，导致利用off计算过程的size的方法中，size没有统计对

            if ((*off)>psize)      //记录平行的block中最大的空间
            {
                 psize=(*off);
            }
	    }
	    else
            stmt(lev,tx,off);
	}

	(*off)=psize; //平行block的空间，利用最大的block计算

	return 0;
}

/*****************************************************************************/
// 函数名  stmt
// 功  能  stmt 语法语义分析
// 说  明  stmt--> ifstm | assstm |callstm | block
/*****************************************************************************/

int stmt(int lev, int* tx, int* off)
{
    if (token.kind == id) {
        int i = found(token.val.idname, *tx);
        if (i == 0) {
            error("sem: Identifier not defined");
            gettoken();
        } else if (table[i].form == proc) {
            CALLstmt(i);
        } else if (table[i].form == var || table[i].form == array) {
            ASSstmt(lev, tx);
        }
    } else if (token.kind == iftoken) {
        IFstmt(lev, tx, off);
    } else if (token.kind == lbrace) {
        block(lev + 1, tx, off);
    } else if (token.kind == dotoken) {
        DOWHILEstmt(lev, tx, off);
    } else if (token.kind == readtoken) {
        READstmt(lev, tx, off);
    } else if (token.kind == writetoken) {
        WRITEstmt(lev, tx, off);
    } else if (token.kind == rettoken) {
        RETstmt(lev, tx, off);
    } else {
        error("sny: Not a legal statement format");
    }
    return 0;
}

/*****************************************************************************/
// 函数名  CALLstm
// 功  能  callstm::=id ‘(’‘)’ ‘;’
// 说  明  检查是否申明
/*****************************************************************************/
int CALLstmt(int i)
{
	struct addrRecord *lab;

	gettoken();
	lab=addrLabel(table[i].address);
    genIR(CALL,NULL,NULL,lab);

    if(token.kind==lparen)
    {
        gettoken();
        if(token.kind==rparen)
        {
            gettoken();
        }
        else
        {
            error("syn:Missing right parenthesis");
        }
    }
    else
    {
        error("syn:Missing left parenthesis");
    }

    if (token.kind == semicolon)
        gettoken();
    else ("sny:The semicolon is missing after 'call'");
    return 0;
}

/*****************************************************************************/
// 函数名  ASSstm
// 功  能  赋值语句的语法语义分析
// 说  明  检查是否申明
/*****************************************************************************/
int ASSstmt(int lev, int* tx)
{
    struct addrRecord *lhs, *rhs;

    lhs = variable(tx, lev);

    if (token.kind == becomes) {
        gettoken();
    } else {
        error("sny: No assignment symbol detected");
    }

    rhs = bexpr(tx, lev);

    if (typematch(lhs, rhs)) {
        if (lhs->addrkind == varkind) { // Simple variable assignment
            genIR(ASS, rhs, NULL, lhs);
        } else { // Array element assignment, lhs is aindexedkind
            genIR(STORE, rhs, lhs, NULL);
        }
    } else {
        error("sem: type mismatch");
    }

    if (token.kind == semicolon) {
        gettoken();
    } else {
        error("sny: Missing semicolon after assignment statement");
    }
    return 0;
}

/*****************************************************************************/
// 函数名  IFstm
// 功  能  if语句语法语义分析
// 说  明   ifstmt::=if bexprthen stmt [else stmt ]
/*****************************************************************************/
int IFstmt(int lev,int *tx,int *off)
{
	int i;
	struct addrRecord *bexprtemp,*temp,*elselab,*nextlab;

    gettoken();
    bexprtemp=bexpr(tx, lev);      //调用布尔表达式函数
    if (bexprtemp->type!=booltype)
    {
        error("sem:type mismatch");
    }
    if (token.kind == thentoken)
    {
        gettoken();
    }
    else
    {
        error("sny:'if' statement is missing 'then'");
    }

    elselab=addrLabel(NewLabel());          //准备好要使用的标号数据结构
    genIR(JPC, bexprtemp, NULL,elselab);   // 生成条件跳转指令，跳转地址未知，暂时写
    stmt(lev,tx, off);
    if(token.kind == elsetoken)                   //如果后面出现ELSE
    {
        gettoken();
        nextlab=addrLabel(NewLabel());
        genIR(JUMP,NULL,NULL,nextlab);     //翻译ELSE后语句之前,先生成无条件跳转指令
        genIR(LAB,NULL,NULL,elselab);      //生成标号，布尔表达式为假跳转的目标
        stmt(lev,tx, off);              //翻译ELSE后语句
        genIR(LAB,NULL,NULL,nextlab);      //生成标号，if语句结束的目标
    }
    else
    {
        genIR(LAB,NULL,NULL,elselab);     //没有ELSE的情况
    }

   return 0;
}

/*****************************************************************************/
// 函数名  RETstm
// 功  能  返回语句的语法语义分析
// 说  明  returnstmt::=return‘;’
//
/*****************************************************************************/
int RETstmt(int lev, int* tx, int* off) {
    (void)lev; (void)tx; (void)off; // [FIX] Suppress unused parameter warnings
    if (token.kind == rettoken) {
        gettoken();
        genIR(RET, NULL, NULL, NULL);
        if (token.kind == semicolon)
            gettoken();
        else
            error("sny: Missing ';' after return");
    }
    return 0;
}

/*****************************************************************************/
// 函数名  DOWHILEstmt
// 功  能  do while语句语法语义分析
// 说  明  stmt→do stmt while bexpr;
/*****************************************************************************/
int DOWHILEstmt(int lev, int* tx, int* off)
{
    // 创建循环开始和结束的标签
    int loop_start_val = NewLabel();
    struct addrRecord* loop_start_lab = addrLabel(loop_start_val);

    int loop_end_val = NewLabel();
    struct addrRecord* loop_end_lab = addrLabel(loop_end_val);

    gettoken(); // 消费 'do' 关键字

    // 生成循环开始的标签
    genIR(LAB, NULL, NULL, loop_start_lab);

    // 解析循环体内的语句
    stmt(lev, tx, off);

    // 检查 'while' 关键字
    if (token.kind != whiletoken)
    {
        error("syn: do-while 语句缺少 'while' 关键字");
        return 0;
    }
    gettoken(); // 消费 'while' 关键字

    // 解析布尔表达式
    struct addrRecord* condition = bexpr(tx, lev);

    // 检查条件表达式的类型
    if (condition->type != booltype)
    {
        error("sem: while 的条件必须是布尔类型");
    }

    // 生成条件为假时跳转到循环结束的指令
    genIR(JPC, condition, NULL, loop_end_lab);
    // 如果条件为真，则无条件跳转回循环开始
    genIR(JUMP, NULL, NULL, loop_start_lab);

    // 生成循环结束的标签
    genIR(LAB, NULL, NULL, loop_end_lab);

    // 检查并消费语句结束的分号
    if (token.kind == semicolon)
    {
        gettoken();
    }
    else {
        error("syn: do-while 语句缺少 ';'");
    }
    return 0;
}


/*****************************************************************************/
// 函数名  READstmt
// 功  能  返回语句的语法语义分析
// 说  明  readstmt::=read ‘(’ variable{‘,’ variable }‘)’ ‘;’
//
/*****************************************************************************/
int READstmt(int lev,int *tx,int *off)
{
   struct addrRecord *temp;
   int i;

    gettoken();
    if (token.kind != lparen) 	{error("sny:Missing left parenthesis"); } /* 格式错误，应是左括号 */
    else
    {
        do{
            gettoken();
            if (token.kind == id)
            {
                i=found(token.val.idname, *tx); /* 查找要读的变量 */
            }
            else
            {
                error("sny:Identifier expected ");
            }

            gettoken();
            if (i == 0)
                {error("sem:Identifier not declared");}  /* read()中应是声明过的变量名 */
            else if (table[i].type == inttype||table[i].type == chartype)
            {
                temp=addrvar(lev, table[i].address,table[i].type);
                genIR(READ,NULL,NULL,temp);
            }
            else
             {
                 error("sny:The type of identifier after 'read' is incorrect");
             }

         } while (token.kind == comma); /* 一条read语句可读多个变量 */
    }
    if(token.kind != rparen)
    {
        error("sny:Missing right parenthesis");  /* 格式错误，应是右括号 */
    }
    else
    {
        gettoken();
    }
    if (token.kind == semicolon)
            gettoken();
    else ("sny:Missing ';' after read");
    return 0;
}


/*****************************************************************************/
// 函数名  WRITEstmt
// 功  能  返回语句的语法语义分析
// 说  明  writestmt::=write ‘(’ expr {‘,’ expr}‘)’ ‘;’
/*****************************************************************************/
int WRITEstmt(int lev,int *tx,int *off)
{
    struct addrRecord *temp;
    int i;

    gettoken();
    if (token.kind == lparen)
    {
        do
        {
            gettoken();
            temp=expr(tx, lev);
            genIR(WRITE,NULL,NULL,temp);
        } while (token.kind == comma);
        if (token.kind != rparen)
        {
            ("sny:The right parenthesis is missing after 'write'");
        }
        else
        {
             gettoken();
        }
    }
    else
    {
        error("sny:Missing left parenthesis");
    }
    if (token.kind == semicolon)
        gettoken();
    else ("sny:Missing ';' after Write");
    return 0;
}
/*****************************************************************************/
// 函数名  typematch
// 功  能  类型检查
// 说  明  进行二元运算的类型检查
/*****************************************************************************/
int typematch(struct addrRecord *addr1 , struct addrRecord *addr2 )
{
  if(addr1->type==addr2->type )
        return 1;
  return 0;
}

/*****************************************************************************/
// 函数名  bexpr
// 功  能  bexpr 语法语义分析
// 说  明  返回代码结果的addr
/*****************************************************************************/
struct addrRecord *bexpr(int* tx, int lev)
{
   struct addrRecord *expr1,*expr2,*temp;

    expr1=expr(tx, lev);
	if(token.kind==ltctoken  )
    {
    	gettoken();
		expr2=expr(tx, lev);
		if (typematch(expr1,expr2))
            {
                temp=NewTemp(booltype);
                genIR(LTC,expr1,expr2,temp);
            }
         else error("sem:type mismatch");
    }
    else if(token.kind==gtctoken)
    {
		gettoken();
		expr2=expr( tx, lev);
        if (typematch(expr1,expr2))
            {
                temp=NewTemp(booltype);
                genIR(GTC,expr1,expr2,temp);
            }
        else error("sem:type mismatch");
    }
    else if(token.kind==eqctoken)
    {
        gettoken();
		expr2=expr( tx, lev);
        if (typematch(expr1,expr2))
            {
                temp=NewTemp(booltype);
                genIR(EQC,expr1,expr2,temp);
            }
        else error("sem:type mismatch");
	}
	else temp=expr1;
	//printf("%d",temp->constant.value);
	return temp;
}



/*****************************************************************************/
// 函数名  expr
// 功  能  expr语法语义分析开始
// 说  明  expr::=term {('+'|'-') term}
/*****************************************************************************/

struct addrRecord *expr(int* ptx, int lev)
{
   struct addrRecord *term1,*term2,*temp;
   enum tokenkind op;

    term1 = term(ptx, lev);
    while (token.kind == addtoken || token.kind == subtoken)
    {
        op = token.kind;
        gettoken();
        term2 = term(ptx, lev);
        if (typematch(term1, term2))
        {
            if (term1->type != inttype)
            {
                error("sem: 加/减法运算的操作数必须是整数类型");
            }
            temp = NewTemp(term1->type);
            if (op == addtoken)
            {
                genIR(ADD, term1, term2, temp);
            }
            else // op == subtoken
            {
                genIR(SUB, term1, term2, temp);
            }
            term1 = temp; // The result of the operation becomes the first operand for the next
        }
        else
        {
            error("sem:type mismatch");
        }
    }
    return term1;
}

/*****************************************************************************/
// 函数名  term
// 功  能  term语法语义分析开始
// 说  明  term::= factor {('*'|'/') factor}
/*****************************************************************************/

struct addrRecord *term(int* tx, int lev)
{
    struct addrRecord *factor1,*factor2,*temp;
    enum tokenkind op;

    factor1 = factor(tx, lev);
    while (token.kind == multoken || token.kind == divtoken)
    {
        op = token.kind;
        gettoken();
        factor2 = factor(tx, lev);
        if (typematch(factor1, factor2))
        {
            if (factor1->type != inttype)
            {
                error("sem: 乘/除法运算的操作数必须是整数类型");
            }
            temp = NewTemp(factor1->type);
            if (op == multoken)
            {
                genIR(MUL, factor1, factor2, temp);
            }
            else // op == divtoken
            {
                genIR(DIV, factor1, factor2, temp);
            }
            factor1 = temp; // The result of the operation becomes the first operand for the next
        }
        else
        {
            error("sem:type mismatch");
        }
    }
    return factor1;
}

/*****************************************************************************/
// 函数名  factor
// 功  能  factor语法语义分析开始
// 说  明  factor::=‘(’expr‘)|variable|num |letter|true|false
/*****************************************************************************/
struct addrRecord *factor(int* tx, int lev)
{
	struct addrRecord *temp;

	if(token.kind == id) {
        temp = variable(tx, lev);
        if (temp->addrkind == aindexedkind) { // It's an array access, we need its value
            struct addrRecord* result = NewTemp(temp->type);
            genIR(LOAD, result, temp, NULL);
            return result;
        }
        return temp; // It was a simple variable
	}
    else if(token.kind == num)
    {
        temp=addrconst(inttype);
        temp->constant.value=token.val.numval;
        gettoken();
        return temp;
    }
    else if(token.kind == lparen)
    {
        gettoken();
        temp=bexpr(tx, lev);
        if (token.kind == rparen)
        {
            gettoken();
        }
        else
        {
            error("sny:Missing right parenthesis");
        }
        return temp;
    }
    else if( token.kind == letter)
    {
        temp=addrconst(chartype);
        temp->constant.c=token.val.ch;
        gettoken();
    }
    else if(token.kind == truetoken ||token.kind == falsetoken )  // 因子为字符常量 */
    {
        temp=addrconst(booltype);
        if (token.kind == truetoken)
        {
            temp->constant.b=1;
            //tempoff=IRcode[i].addr3->constant.value;      /*开辟空间，改变top指针*/
        }
        else if (token.kind == falsetoken)
        {
            temp->constant.b=0;
        }
        gettoken();
    }
	return temp;
}

/*****************************************************************************/
// 函数名  variable
// [NEW]: 解析普通变量或数组元素存取
/*****************************************************************************/
struct addrRecord* variable(int* tx, int lev) {
    struct addrRecord *temp;
    int i = found(token.val.idname, *tx);
    if (i == 0) {
        error("sem: Identifier not declared");
        gettoken();
        return NULL;
    }

    char saved_name[al+1];
    strcpy(saved_name, table[i].name);
    
    enum datatype var_type = table[i].type;
    int var_level = table[i].level;
    int var_addr = table[i].address;
    
    gettoken(); // consume id

    if (token.kind != lbracktoken) { // Simple variable
        if (table[i].form != var) {
            error("sem: Identifier is not a simple variable");
        }
        temp = addrvar(var_level, var_addr, var_type);
        strcpy(temp->name, saved_name);
        return temp;
    }

    // Array element
    if (table[i].form != array) {
        error("sem: Identifier is not an array");
    }
    gettoken(); // consume '['
    struct addrRecord* index_expr = expr(tx, lev);
    if (index_expr->type != inttype) {
        error("sem: Array index must be an integer");
    }

    if (token.kind != rbracktoken) {
        error("syn: Missing ']' in array access");
        gettoken(); // Try to recover
        return NULL;
    }
    gettoken(); // consume ']'

    // Generate address calculation IR
    struct addrRecord* low_bound = addrconst(inttype);
    low_bound->constant.value = table[i].low;
    struct addrRecord* t1 = NewTemp(inttype);
    genIR(SUB, index_expr, low_bound, t1);

    struct addrRecord* element_size = addrconst(inttype);
    element_size->constant.value = (table[i].type == inttype) ? 2 : 1;
    struct addrRecord* t2_offset = NewTemp(inttype);
    genIR(MUL, t1, element_size, t2_offset);

    // Create the aindexedkind record
    struct addrRecord* a_ref = (struct addrRecord*) malloc(sizeof(struct addrRecord));
    a_ref->addrkind = aindexedkind;
    a_ref->type = var_type;
    
    struct addrRecord *base_rec = addrvar(var_level, var_addr, var_type);
    strcpy(base_rec->name, saved_name);

    a_ref->constant.a_indexed.base = base_rec;
    a_ref->constant.a_indexed.offset = t2_offset;
    
    return a_ref;
}

/*****************************************************************************/
// 函数名  error
// 功  能  错误信息输出
// 说  明  有错就停止
/*****************************************************************************/
void error(const char * message)
{
	printf("error : %s\n",message);
	err ++;
	// exit(0);
}

/*****************************************************************************/
// 函数名  IRoptimal
// 功  能  中间代码的优化
// 说  明  有
/*****************************************************************************/
void IRoptimal(int n)
 {
   int i=0;
   while  (i<n)
   {
	 switch(IRcode[i].IRcodename)
	 {
	    case ADD:     constMerge(i);         break;
        case SUB:     constMerge(i) ;        break;
        case DIV:     constMerge(i);        break;
        case MUL:     constMerge(i) ;        break;
        default:break;
	 }
	 i++;
   }
 }
/*****************************************************************************/
// 函数名  constMerge
// 功  能  常量合并
// 说  明
/*****************************************************************************/
void constMerge(int i)
{
    if(IRcode[i].addr1->addrkind==constkind &&  IRcode[i].addr2->addrkind==constkind )
       if(IRcode[i].addr1->type==inttype &&  IRcode[i].addr2->type==inttype)
        {

            switch(IRcode[i].IRcodename)
            {
                case ADD:   IRcode[i].addr1->constant.value=IRcode[i].addr1->constant.value+IRcode[i].addr2->constant.value; break;
                case SUB:   IRcode[i].addr1->constant.value=IRcode[i].addr1->constant.value-IRcode[i].addr2->constant.value; break;
                case MUL:   IRcode[i].addr1->constant.value=IRcode[i].addr1->constant.value*IRcode[i].addr2->constant.value; break;
                case DIV:   IRcode[i].addr1->constant.value=IRcode[i].addr1->constant.value/IRcode[i].addr2->constant.value; break;
                default:    break;
            }
            IRcode[i].IRcodename=ASS;
            IRcode[i].addr2=NULL;
        }
}

/*****************************************************************************/
// 函数名  objcode
// 功  能  将中间代码转换成目标代码
// 说  明  参数n是中间代码数量
/*****************************************************************************/
void objcode(int n)
{
    int curIR=0;

    curin=0;         //目标指令指令写入代码段的地址初始化，第一条目标指令的地址为0
                     //curin是全局变量，仅能通过emit函数修改
    jptx=0;
    labtx=0;
    temptx=0;

    //initlabtable();
    //initjptable();

    while  (curIR<=n)
    {
        switch(IRcode[curIR].IRcodename)
        {
            case	ADD:
            case	SUB:
            case	MUL:
            case	DIV:
            case	LTC:
            case	GTC:
            case    EQC:    binaryopGen(curIR);
                            break;
            case    ASS:
                        sourceOperandGen(IRcode[curIR].addr1,ax);                /*左操作数值存在ax中*/
                        thirdOperandGen(curIR,ax);
                        break;
            case    JUMP:   jumpGen(curIR);         break;
            case    JPC:    jpcGen(curIR);          break;
            case    LAB:    labGen(curIR);          break;
            case    CALL:	callGen(curIR);		    break;      /*过程调用语句*/
            case    ENTRY:	entryGen(curIR);        break;      /*过程入口声明*/
            case    RET:	retGen();	            break;      /*过程出口声明*/
            case    WRITE:	writeGen(curIR);		break;
            case    READ:	readGen(curIR);		    break;
            case    MENTRY:	entryGen(curIR);		break;
            case LOAD: // [NEW]
                {
                    struct addrRecord* dest = IRcode[curIR].addr1;
                    struct addrRecord* aref = IRcode[curIR].addr2;
                    struct addrRecord* base = aref->constant.a_indexed.base;
                    struct addrRecord* offset = aref->constant.a_indexed.offset;
                    sourceOperandGen(offset, bx); // offset -> bx
                    emit(opLD, ax, base->constant.value, bx); // ax = Mem[base_addr + bx]
                    IRcode[curIR].addr3 = dest; // Use addr3 for thirdOperandGen
                    thirdOperandGen(curIR, ax);
                }
                break;
            case STORE: // [NEW]
                {
                    struct addrRecord* src = IRcode[curIR].addr1;
                    struct addrRecord* aref = IRcode[curIR].addr2;
                    struct addrRecord* base = aref->constant.a_indexed.base;
                    struct addrRecord* offset = aref->constant.a_indexed.offset;
                    sourceOperandGen(src, ax); // src -> ax
                    sourceOperandGen(offset, bx); // offset -> bx
                    emit(opST, ax, base->constant.value, bx); // Mem[base_addr + bx] = ax
                }
                break;
            default :  error(" IR:intermediate code name is error!\n");break;
        }
	 curIR++;
   }
   //emit(opHALT,0,0,0);
}

/*****************************************************************************/
// 函数名 	binaryopGen
// 功  能 	生成二元运算的目标代码
// 说  明	参数curIR是正在分析的中间代码的编号
/*****************************************************************************/
void	binaryopGen(int curIR)
{
    int t;
    enum datatype tk;
    enum IRcode_name irname;

    sourceOperandGen(IRcode[curIR].addr1,ax);                     /*取左操作数值存在ax中*/
	sourceOperandGen(IRcode[curIR].addr2,bx);                     /*取右操作数值存在bx中*/
	irname=IRcode[curIR].IRcodename;
    if (irname==ADD || irname==SUB||irname==MUL||irname==DIV)
        {
            switch(irname)         /* 根据不同操作符，生成对应的计算指令，计算结果存ax*/
            {
                case	ADD:
                        //j=getReg(i);
                        emit(opADD,ax,ax,bx);
                        break;
                case	SUB:    emit(opSUB,ax,ax,bx);
                        break;
                case	MUL:    emit(opMUL,ax,ax,bx);
                        break;
                case	DIV:    emit(opDIV,ax,ax,bx);
                        break;
            }
            thirdOperandGen(curIR,ax);
        }
        else if (irname==LTC|| irname==GTC||irname==EQC)
        {
            switch(irname)
            {

                case	LTC:      //当前中间代码  LTC addr1，addr2,addr3                         比较addr1<addr2
                        emit(opSUB,flag,ax,bx);
                        emit(opJNL,0,0,0);                                          //跳转的目标待回填
                        enterjp(curin-1,IRcode[curIR].addr3->constant.value,tempk); // 登记不完整的目标指令，目标是临时变量
                        //entertempV(IRcode[curIR].addr3);    //加上去则LTC中的临时变量就会分配空间，不加则不分配空间
                        break;
                case	GTC:
                        emit(opSUB,flag,ax,bx);
                        emit(opJNG,0,0,0);
                        enterjp(curin-1,IRcode[curIR].addr3->constant.value,tempk); // 登记不完整的目标指令
                        //entertempV(IRcode[curIR].addr3);
                        break;
                 case	EQC:
                        emit(opSUB,flag,ax,bx);
                        emit(opJNE,0,0,0);
                        enterjp(curin-1,IRcode[curIR].addr3->constant.value,tempk);// 登记不完整的目标指令
                        //entertempV(IRcode[curIR].addr3);
                        break;
                default:  break;
            }

        }
}
/*****************************************************************************/
// 函数名 	thirdOperandGen
// 功  能 	生成算术运算的目标代码
// 说  明	参数curIR是正在分析的中间代码的编号
/*****************************************************************************/
void	thirdOperandGen(int curIR,int r)
{
    int t,j;
    enum datatype tk;
    switch(IRcode[curIR].addr3->addrkind)                   /* 处理第三个操作数，根据目标操作数临时变量或者变量进行不同的处理*/
    {
            case  constkind:
                    error(" IR：constants cannot be stored!\n");   /* 常量不能存储*/
                    break;
            case  varkind:
                        emit(opST,r,IRcode[curIR].addr3->constant.value,bp);        /*计算结果放入内存*/
                        break;
                case  tempkind:
                        t=IRcode[curIR].addr3->constant.value;

                        j=foundTemp(t);
                        if(j != 0 )                   //找到同名的临时变量
                        {
                            error(" IR：Temp variable is duplicated!\n");   /* 临时变量重复*/
                        }
                        else          /*当前标号还没有记录过,说明跳转指令还无法直接生成完整的指令，所以登记跳转指令表*/
                        {
                            entertempV(IRcode[curIR].addr3);
                            emit(opST,r,temptable[temptx].address,bp);         //计算结果放入内存
                        }

                        break;
                default:  break;
    }
}

/*****************************************************************************/
// 函数名  entertempV
// 功  能  登记临时变量符号表
// 说  明
/*****************************************************************************/
void entertempV(struct addrRecord  *addr)
{
	enum datatype tk;
	if (temptx> tempmax)
    {
		error(" obj:Temporary variable table out of bounds ");
	}
	else
    {

        temptx++;                       //第一行空出
        tk=addr->type;
        temptable[temptx].tnum = addr->constant.value;
        temptable[temptx].type = addr->type;
        temptable[temptx].address = tempoff;
        if (tk==inttype)
        {
            tempoff=tempoff+2;
            //emit(opLDA,top,2,top);        //在栈上面开辟空间，在进入block 开辟的空间包括了临时变量，则不需要每次修改top
        }
        else if (tk==booltype ||tk==chartype )
        {
        tempoff=tempoff+1;
        //emit(opLDA,top,1,top);       //在栈上面开辟空间
        }
    }
}

/*****************************************************************************/
// 函数名   foundTemp
// 功  能  在临时变量符号表中查找的指定临时变量
// 说  明   参数tnum是待查询的临时变量编号
/*****************************************************************************/
int foundTemp(int tnum)
{
	int i;        //labtable[0]是留出来的
    i=temptx;

	temptable[0].tnum=tnum;
	while (temptable[i].tnum!=tnum)
    {
        i--;
    }
	return i;
}

/*****************************************************************************/
// 函数名 	sourceOperandGen
// 功  能 	取源操作数到指定寄存器
// 说  明	分操作数为常数、变量处理
/*****************************************************************************/
void  sourceOperandGen(struct addrRecord  *addr,int reg)
{
	int t=0;
	int j;
	switch(addr->addrkind)
	{
        case  constkind:	                                    /* ****************常量处理**************/
			{
			    if (addr->type==inttype)
                    emit(opLDC,reg,addr->constant.value,0);     /* 整型常量放reg */
                else if (addr->type==chartype) // Corrected from '=' to '=='
                    emit(opLDC,reg,addr->constant.c,0);         /* 字符常量放reg */
                else if (addr->type==booltype) // Corrected from '=' to '=='
                    emit(opLDC,reg,addr->constant.b,0);         /* bool常量放reg */
			}
        	break;
        case  varkind:
            emit(opLD,reg,addr->constant.value,bp);        /*变量放寄存器reg*/
            break;
        case  tempkind:
            t=addr->constant.value;

            j=foundTemp(t);
            if(j == 0 )                /*临时变量还没登记临时符号表*/
            {
                error(" IR:Temporary variables can not be referenced before they are generated !\n");   /* 临时变量还没有生成就引用*/
            }
            else                      /*临时变量已经登记在登记临时符号表*/
            {
                emit(opLD,reg,temptable[j].address,bp);           /*临时变量bp+table[t].address放寄存器reg*/
            }
			break;
        default:  break;
	}
}
/*****************************************************************************/
// 函数名 emit
// 功  能 生成目标指令函数
// 说  明 该函数一条VM指令
/*****************************************************************************/
void emit( enum objop iop, int r, int d,int s)

{
      if (curin >= ISIZE)
	{
		error("obj:The target program is too long"); /* 程序过长 */
    }
     else
     {
        iMem [curin].iop=iop;
        iMem [curin].iarg1 =r;
        iMem [curin].iarg2 =d;
        iMem [curin].iarg3 =s;
        curin++;                           /*写入代码段的指令编号+1*/
      };
}

/*****************************************************************************/
// 函数名 	jumpGen
// 功  能	处理跳转指令
// 说  明   curIR表示正在处理的中间代码编号
/*****************************************************************************/
void jumpGen(int curIR)
{
    int j,k=1,f,lab;

    emit(opJUMP,0,0,0);
    lab=IRcode[curIR].addr3->constant.value;  //当前跳转指令的目标标号


    j=foundlab_labtable(lab);

    if(j != 0 )
    {
        iMem[curin-1].iarg1=labtable[j].taddr;   /* 计算标号对应的目标指令编号，修改当前的跳转指令目标*/
    }
    else          /*当前标号还没有记录过,说明跳转指令还无法直接生成完整的指令，所以登记跳转指令表*/
    {

        enterjp(curin-1,lab,labk);
    }
}
/*****************************************************************************/
// 函数名 	jpcGen
// 功  能	处理跳转指令
// 说  明   curIR表示正在处理的中间代码编号
/*****************************************************************************/
void jpcGen(int curIR)
{
    int j,k,i,t,lab;

    t=IRcode[curIR].addr1->constant.value;  //当前跳转指令的条件：临时变量
    lab=IRcode[curIR].addr3->constant.value;  //当前跳转指令的目标标号

    k=foundlab_jptable(t,jptx,tempk);   // 找临时变量是否已经计算出来

    if(k != 0 )   //找到了临时变量
    {
        jptable[k].lab=lab;
        jptable[k].kind=labk;
        i=jptable[k].pending;
    }
    else
    {
        error("JPC refers the error temp!");
    }

    j=foundlab_labtable(lab);

    if(j != 0 )
    {
        backpatchobj(lab,labtable[j].taddr);
        //iMem[i].iarg1=labtable[j].taddr;  //计算标号对应的目标指令编号，修改当前的跳转指令目标//
    }
}

/*****************************************************************************/
// 函数名  enterjp
// 功  能  登记跳转指令符号表
// 说  明
/*****************************************************************************/
void enterjp(int taddr,int lab,enum jpkind k)
{
	int i;

	if (jptx> jpmax)
    {
		error(" obj:Jump instruction table out of bounds ");
	}
	else
    {
        jptx++;
        jptable[jptx].pending=taddr;   /* 把待回填目标跳转指令编号记录下来*/
        jptable[jptx].lab=lab;      /* 把目标标号记录下来*/
        jptable[jptx].kind=k;
    }
}


/*****************************************************************************/
// 函数名  enterlab
// 功  能  登记标号符号表
// 说  明  查询当前标号lab是否登记过，若没有则登记
//         有，则报错
/*****************************************************************************/
void enterlab(int lab,int in)
{
	int j;


	j=foundlab_labtable(lab);


	if(j != 0 )
    {
        error("IR:IR:Same name label duplicate declaration");
    }
	else if (labtx> labmax)
    {
		error(" obj:Label table out of bounds ");
	}
    else
    {

        labtx++;
        labtable[labtx].lab=lab;                /* 标号编号记录下来*/
        labtable[labtx].taddr=in;             /* 标号对应的目标跳转指令记录下来*/

    }
}

/*****************************************************************************/
// 函数名   foundlab_labtable
// 功  能  在标号表中查找的指定标号lab
// 说  明
/*****************************************************************************/
int foundlab_labtable(int lab)
{
	int i;        //labtable[0]是留出来的
    i=labtx;

	labtable[0].lab=lab;
	while (labtable[i].lab!=lab)
    {
        i--;
    }
	return i;
}

/*****************************************************************************/
// 函数名   foundlab_jptable
// 功  能  在跳转指令表中从jtx开始查找指定类型k的编号lab
// 说  明
/*****************************************************************************/
int foundlab_jptable(int lab,int jtx,enum jpkind k)
{
	int i;        //labtable[0]是留出来的
    i=jtx;

	jptable[0].lab=lab;
	while (!(jptable[i].lab==lab&&jptable[i].kind==k))
    {
        i--;
    }
	return i;
}

/*****************************************************************************/
// 函数名 	labelGen
// 功  能 	处理LAB中间代码
// 说  明	curin是当前正在处理的中将代码编号
/*****************************************************************************/
void	labGen(int curIR)
{
    int lab;
    lab=IRcode[curIR].addr3->constant.value;     //取当前标号

    enterlab(lab,curin);          //判断lab是否需要的登记，并进行相应的处理
    backpatchobj(lab,curin);      //检查是否有待回填指令的目标是lab，并进行回填处理
}



/*****************************************************************************/
// 函数名 	callGen
// 功  能	生成Cll的目标代码
// 说  明   curIR是正在处理的中间代码编号
/*****************************************************************************/
void	callGen(int curIR)
{
    int lab;
    int j,k=0,f;
    emit(opLDA,ax,2,pc);
    emit(opPUSH,ax,0,0);                      //返回地址入栈
    lab=IRcode[curIR].addr3->constant.value;   //当前跳转指令的目标标号

    j=foundlab_labtable(lab);         //目标标号是否定义过了

    if(j != 0 )             //如果目标标号定义过
    {
          emit(opJUMP,labtable[j].taddr,0,0);       //pc寄存器的值改为call中跳转目标
    }
    else    /*目标标号还没有定义过,说明跳转指令还无法直接生成完整的指令，所以登记跳转指令表*/
    {
            enterjp(curin-1,lab,labk);      //将当前跳转指令的信息登记
    }
}
/*****************************************************************************/
// 函数名 	backpatchobj
// 功  能	当定义性标号lab和对应的目标in出现，回填目标指令中跳转指令的目标
// 说  明   参数是跳转的目标和标号
/*****************************************************************************/
void	backpatchobj(int lab,int in)
{
    int i,j,k,f,t;

    i=1;
    while(i<=jptx)                       //检查待回填的目标指令中，是否有跳转目标是参数lab的，如果有，可能不唯一
    {
        j=foundlab_jptable(lab,i,labk);

        if(j != 0 )         //找到了登记的标号
        {
            k=jptable[j].pending;
            iMem[k].iarg1=in;      // 回填
            t=j;

            while (t<jptx)         // 回填完删除已经回填的指令记录
                {
                    jptable[t].pending=jptable[t+1].pending;
                    jptable[t].lab=jptable[t+1].lab;
                    jptable[t].kind=jptable[t+1].kind;
                    t++;
                }
            jptx--;
        }
        else { // 如果在 jptable 中找不到，就跳过，避免无限循环
            i++;
        }
    }
}


/*****************************************************************************/
// 函数名 	entryGen
// 功  能	开始一个新过程的中间代码处理
// 说  明
/*****************************************************************************/
void	entryGen(int curIR)
{
    int lab;
    int psize; // 过程的空间

    enum IRcode_name i;

    lab=IRcode[curIR].addr3->constant.value;   //当前过程标号


    enterlab(lab,curin);                       //检查是否需要登记标号，并进行处理

    backpatchobj(lab,curin);                    //检查是否有待回填指令的目标是lab的，并进行回填处理

    emit(opPUSH,bp,0,0);            /*保存主调过程的基地址，也是过程的第一条语句*/
    emit(opMOV,bp,top,0);           /*建立被调过程的基地址*/

    psize=IRcode[curIR].addr2->constant.value+IRcode[curIR].addr1->constant.value;     //一次性开辟包括临时变量的空间
    emit(opLDA,top,psize,bp);       /*开辟空间，改变top指针*/


    temptx=0;
    tempoff=IRcode[curIR].addr2->constant.value;      //临时变量分配起始地址
    //labtx=0;    //处理的标号初始化
    //jptx=0;     //处理的跳转指令初始化
}


/*****************************************************************************/
// 函数名 	retGen
// 功  能	退出过程
// 说  明
/*****************************************************************************/
void	retGen()
{
  emit(opMOV,top,bp,0);           /*释放活动记录的空间*/
  emit(opPOP,bp,0,0);           /*还原主调过程的基地址*/
  emit(opPOP,pc,0,0);           /*返回主调过程的断点*/
 }


/*****************************************************************************/
// 函数名 	readGen
// 功  能	输入语句
// 说  明
/*****************************************************************************/
void	readGen(int curIR)
{

  if(IRcode[curIR].addr3->type==inttype)
    {
        emit(opIN,ax,0,0);
    }
    else if(IRcode[curIR].addr3->type==chartype)
    {
        emit(opIN,ax,1,0);
    }
    else if(IRcode[curIR].addr3->type==booltype)
    {
        emit(opIN,ax,2,0);
    }
    thirdOperandGen(curIR,ax);
 }



/*****************************************************************************/
// 函数名 	writeGen
// 功  能	输出过程
// 说  明
/*****************************************************************************/
void writeGen(int curIR)
{
    sourceOperandGen(IRcode[curIR].addr3,ax);
    if(IRcode[curIR].addr3->type==inttype)
    {
        emit(opOUT,ax,0,0);
    }
    else if(IRcode[curIR].addr3->type==chartype)
    {
        emit(opOUT,ax,1,0);
    }
    else if(IRcode[curIR].addr3->type==booltype)
    {
        emit(opOUT,ax,2,0);
    }
 }


/**************************************************************************/
//函数名  printobject
//功  能  打印中间代码序列
//说  明
/***************************************************************************/
void  PrintObject()
{   int i = 0;
	while (i<curin)
	{ printf("[%d]  ",i);
	  PrintOneObj(i);
	  printf("\n");
	  i++;
	}
}

/*************************************************************************/
// 函数名  PrintOneObj
// 功  能  打印一条中间代码
// 说  明
/*************************************************************************/
void PrintOneObj(int i)
{
    enum objop objname;
    objname=iMem[i].iop;

    if(objname==opADD||objname==opSUB||objname==opMUL||objname==opDIV)
        {
            switch(objname)
            {	case	opADD:		printf("ADD ");    break;
                case	opSUB:      printf("SUB ");      break;
                case	opMUL:      printf("MUL ");      break;
                case	opDIV:		printf("DIV ");      break;
                default:  break;
            }
            PrintREGname(iMem[i].iarg1);
            printf(" ");
            PrintREGname(iMem[i].iarg2);
            printf(" ");
            PrintREGname(iMem[i].iarg3);
        }
    else if (objname==opJNL)
    {
        printf("JNL ");
        printf("%d",iMem[i].iarg1);
    }
    else if (objname==opJNG)
    {
        printf("JNG ");
        printf("%d",iMem[i].iarg1);
    }
    else if (objname==opJNE)
    {
        printf("JNE ");
        printf("%d",iMem[i].iarg1);
    }
    else if (objname==opJUMP)
    {
        printf("JUMP ");
        printf("%d",iMem[i].iarg1);
    }
    else if (objname==opPUSH)
    {
        printf("PUSH ");
        PrintREGname(iMem[i].iarg1);
    }
    else if (objname==opPOP)
    {
        printf("POP ");
        PrintREGname(iMem[i].iarg1);
    }
    else if (objname==opLD)
    {
        printf("LD ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);
        printf(" ");
        PrintREGname(iMem[i].iarg3);
    }
    else if (objname==opST)
    {
        printf("ST ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);     // 第二个是立即数
        printf(" ");
        PrintREGname(iMem[i].iarg3);
    }
    else if (objname==opLDA)
    {
        printf("LDA ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);     // 第二个是立即数
        printf(" ");
        PrintREGname(iMem[i].iarg3);
    }
    else if (objname==opLIT)
    {
        printf("LIT ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%c",iMem[i].iarg2);     // 第二个是字符
    }
    else if (objname==opLDC)
    {
        printf("LDC ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);     // 第二个是立即数
    }
    else if (objname==opMOV)
    {
        printf("MOV ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        PrintREGname(iMem[i].iarg2);
    }
    else if (objname==opIN)
    {
        printf("IN ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);
    }
    else if (objname==opOUT)
    {
        printf("OUT ");
        PrintREGname(iMem[i].iarg1);
        printf(" ");
        printf("%d",iMem[i].iarg2);
    }
   /* else if (objname==opHALT)
    {
        printf("HALT ");
    }*/
}

/*****************************************************************************/
// 函数名  PrintREGname
// 功  能  打印寄存器名字
// 说  明
/*****************************************************************************/
void  PrintREGname(int r)
{
     switch(r)
        {	case	ax:		printf("ax");    break;
            case	bx:     printf("bx");      break;
            case	cx:     printf("cx");      break;
            case	dx:		printf("dx");      break;
            case	flag:	printf("flag");     break;
            case	top:	printf("top");     break;
            case	bp:		printf("bp");     break;
            case	pc:		printf("pc");     break;
            default:  break;
        }
}

/********************************************************************************/
// 函数名  vmachine
// 功  能  解释目标代码op r d s
// 说  明
/********************************************************************************/

void vm()     //执行虚拟机代码
{
    int r,d,s;
    int m;

	INSTRUCTION ip;   /* 存放当前指令 */

	printf("start SIMPLE!\n");
	reg[top] = 0;     //初始化
	reg[bp] = 0;
	reg[pc] = 0;
	//dMem[0] = curin-1;

	do {

		ip = iMem[reg[pc]];    /* 读当前指令 */
        r = ip.iarg1;
        d = ip.iarg2;
        s = ip.iarg3;
		reg[pc]=reg[pc]+1;
		switch (ip.iop)
		{
            case opIN:
                switch (d)
                {
                    case 0:
                        printf ("Input an int value: " ) ;
                        scanf("%d", &(reg[r]));
                        break;
                    case 1:
                        printf ("Input a char :") ;
                        scanf(" %c",&reg[r]);                          // scanf中%之前的空格不能省，省略会自动读取之前的回车
                                                                       // 后续将使用字母的ASSCII值
                        break;
                    case 2:
                        printf ("Input an bool value:" ) ;
                        scanf("%d", &(reg[r]));
                        break;
                }
				break;
            case opOUT :
                switch (d)
                {
                    case 0:  printf ("output an int value:  %d\n", reg[r] ) ;    break;
                    case 1:  printf ("output a char:  %c\n", reg[r] ) ;    break;
                    case 2:  printf ("output:  %d\n", reg[r] ) ;    break;
                }
                break;
            case opADD:
                reg[r] = reg[d]+reg[s];
                break;
            case opSUB:
                reg[r] = reg[d]-reg[s];
                break;
            case opDIV:
                 if ( reg[s] != 0 )
                    reg[r] = reg[d]/reg[s];
                else
                    printf("Zero divisor!!!");
                break;
            case opMUL:
                reg[r] = reg[d]*reg[s];
                break;
            case opPUSH:
                dMem[reg[top]] =reg[r];
                reg[top]=reg[top]+1;
                break;
            case opPOP:
                reg[top]=reg[top]-1;
                reg[r]= dMem[reg[top]];
                break;
            case opLD:
                m=d+reg[s];
                reg[r] = dMem[m];
                break;
            case opST:
                m=d+reg[s];
                dMem[m] =reg[r];
                break;
            case opLDA:
                reg[r] = d+reg[s];
                break;
            case opLDC:
                reg[r] = d;
                break;
            case opMOV:
                reg[r] = reg[d];
                break;
            case opJNL:
                if(reg[flag]>=0)
                    reg[pc]=r;
                break;
            case opJNG:
                if(reg[flag]<=0)
                    reg[pc]=r;
                break;
            case opJNE:
                if(reg[flag]!=0)
                    reg[pc]=r;
                break;
            case opJUMP:
                reg[pc]=r;
                break;
        }
	} while (reg[pc]!= 0);
}