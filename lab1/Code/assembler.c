//Include libraries
#include <stdio.h> /* standard input/output library */
#include <stdlib.h> /* Standard C Library */
#include <string.h> /* String operations library */
#include <ctype.h> /* Library for useful character operations */
#include <limits.h> /* Library for definitions of common variable type characteristics */


//GIVEN SYMBOL TABLE CODE
#define MAX_LABEL_LEN 12    
#define MAX_SYMBOLS 255
typedef struct {
	int address; //addresses must be stored as decimal numbers?
	char label[MAX_LABEL_LEN + 1];	/* Question for the reader: Why do we need to add 1? */
} TableEntry;
TableEntry symbolTable[MAX_SYMBOLS];
int numSymbols = 0;

typedef struct{
    char opcode[6]; //longest opcode is 5 char + \0
    int hex;
    int num_args;
    int id;
}opCode;

opCode opCodeLibrary[];


#define MAX_LINE_LENGTH 255
	enum
	{
	   DONE, OK, EMPTY_LINE
	};

int readAndParse(
    FILE * pInfile, // What file is being parsed
    char * pLine,   // What line is being parsed
    char ** pLabel, // Label
    char ** pOpcode,// OpCode
    char ** pArg1,  // Argument 1
    char ** pArg2,  // Argument 2
    char ** pArg3,  // Argument 3
    char ** pArg4   // Argument 4
);

int isOpcode(char*);

int toNum( char * pStr );


//open files
void openFiles(char* arg1, char* arg2, FILE** infile, FILE** outfile);

//close files
void closeFiles(char* arg1, char* arg2, FILE** infile, FILE** outfile);
//First Pass
int firstPass(FILE** infile, FILE** outfile);

//Second Pass
int secondPass(FILE** infile, FILE** outfile);

//takes instruction/line and returns hex code
int instructionToHex(char* opCode, char* arg1, char* arg2, char* arg3, char* arg4);

//reg to number
int regToDec(char* reg);

//checks if string is register or immediate value;
int regOrImm(char*);

int searchSymTable(char* sym);

int findOffset(int address);

//SET BY ORIG
int base_address;
//to keep track of PC
int program_counter = 0;
//bool for ORIG
int ORIG_REACHED = 0;

//main
int main(int argc, char* argv[]){


    FILE* infile;
    FILE* outfile;

    openFiles(argv[1], argv[2], &infile, &outfile);
    
    if(firstPass(&infile, &outfile)){
        printf("ERROR: First Pass Failed");
        return 1;
    }

    closeFiles(argv[1], argv[2], &infile, &outfile);
    openFiles(argv[1], argv[2], &infile, &outfile);
    
    if(secondPass(&infile, &outfile)){
        printf("ERROR: First Pass Failed");
        return 1;
    }
    closeFiles(argv[1], argv[2], &infile, &outfile);

    return 0;
}





void openFiles(char* arg1, char* arg2, FILE** infile, FILE** outfile){
    *infile = fopen(arg1, "r");
    *outfile = fopen(arg2, "w");

    if (!infile) {
       printf("Error: Cannot open file %s\n", arg1);
       exit(4);
		 }
    if (!outfile) {
       printf("Error: Cannot open file %s\n", arg2);
       exit(4);
    }
}


void closeFiles(char* arg1, char* arg2, FILE** infile, FILE** outfile){
    fclose(*infile);
    fclose(*outfile);
}

int firstPass(FILE** infile, FILE** outfile){
    char lLine[MAX_LINE_LENGTH + 1], *lLabel, *lOpcode, *lArg1,
	        *lArg2, *lArg3, *lArg4;

	int lRet;

    //-------------------------------------------FIRST PASS START------------------------------------------------------//

    do{
        lRet = readAndParse( *infile, lLine, &lLabel,
		&lOpcode, &lArg1, &lArg2, &lArg3, &lArg4 );
        //printf("OUTPUT = %d\n", lRet);
	    if( lRet != DONE && lRet != EMPTY_LINE )
		{

            //if .ORIG, set the base address
            if(!strcmp(".orig", lOpcode)){
                base_address = toNum(lArg1);
                ORIG_REACHED = 1;
                program_counter = base_address;
                continue;
                //wait to print the orig address until the second pass, right now only used for symbol table.
                //prints arg1 as a hex number. If it is a decimal number, convert to hex then print.
            }
            else if(!ORIG_REACHED) continue;
            
            //if there is a label, add it to the symbol table
            if(*lLabel != '\0' && numSymbols < MAX_SYMBOLS){
                //printf("Adding %s to Symbol Table at address: %04X\n", lLabel, program_counter);
                symbolTable[numSymbols].address = program_counter; //each line is 2 bytes, address space is one byte. May have to make a dec_to_hex function. --Nevermind, addresses are stored as decimals and converted to print.
                strcpy(symbolTable[numSymbols].label, lLabel); //moves lLabel into symbol table
                numSymbols++;

            }

            program_counter+=2; //keeps track of how far the PC is from ORIG
		}
	   } while( lRet != DONE );


    return 0;
    //-------------------------------------------------FIRST PASS COMPLETE-----------------------------------------------//
}


int secondPass(FILE** infile, FILE** outfile){ //-------------------SECOND PASS
    char lLine[MAX_LINE_LENGTH + 1], *lLabel, *lOpcode, *lArg1,
	        *lArg2, *lArg3, *lArg4;

	int lRet;

    ORIG_REACHED = 0;
    	do{
        //printf("LINE: %d\n", line);
        lRet = readAndParse( *infile, lLine, &lLabel,
		&lOpcode, &lArg1, &lArg2, &lArg3, &lArg4 );
        //printf("OUTPUT = %d\n", lRet);
	    if( lRet != DONE && lRet != EMPTY_LINE )
		{
            
            char out_hex[5];//4th inded is null termination
            //if .ORIG, set the base address
            if(!strcmp(".orig", lOpcode)){
                fprintf(*outfile, "0x%04x\n", base_address);
                ORIG_REACHED = 1;
                program_counter = base_address;
                continue;
            }
            if(!ORIG_REACHED) continue; //cycle until .ORIG is reached
            
            int output;

            if(!strcmp(".fill", lOpcode)){
                output = toNum(lArg1) & 0x0000FFFF;
                fprintf(*outfile, "0x%04X\n", output);
                program_counter+=2;
                continue;
            }

            
            //calls to print out hex based on line values, but should not call if psuedo-op
            if(!isOpcode(lOpcode)){
                output = instructionToHex(lOpcode, lArg1, lArg2, lArg3, lArg4);
                output = output & 0x0000FFFF;
                fprintf(*outfile, "0x%04X\n", output);
            }
            program_counter+=2;
		}
	   } while( lRet != DONE );
    return 0;
}//-------------------------------------------------SECOND PASS COMPLETE

int instructionToHex(char* opCode, char* arg1, char* arg2, char* arg3, char* arg4){

    //4 digits
    // 3_ 2_ 1_ 0_
    int output = 0x0000;


    int id = -1;

    for(int i = 0; i < 28; i++){
        if(!strcmp(opCode, opCodeLibrary[i].opcode)){
            id = opCodeLibrary[i].id;
        }
    }

    if(id == -1){
        return -1;
    }

    output += opCodeLibrary[id].hex << 12;

    if (id == 0) { // add
        //arg1 is bits 11, 10, 9 -->Destination Register
        output += regToDec(arg1) << 9;
        //arg2 is bits 8, 7, 6 --> Source Register 1
        output += regToDec(arg2) << 6;
        //bit 5 is 0 for first version, 1 for immediate version
        if(!regOrImm(arg3)){ //is register
            //first version bits 4, 3, are 0. bits 2,1,0 --> SR2
            //clear bits 5, 4 and 3
            output & 0xFFC7;
            //add sr2
            output += regToDec(arg3);
        }
        else{
            //second version bits 4, 3, 2, 1, 0 are immediate
            output += 1<<5;
            //OR (set) bits 0-4 with imm
            output |= (toNum(arg3) & 0x1F);
        }  
    }
    else if (id == 1) { // and
        //arg1 is bits 11, 10, 9 -->Destination Register
        output += regToDec(arg1) << 9;
        //arg2 is bits 8, 7, 6 --> Source Register 1
        output += regToDec(arg2) << 6;
        //bit 5 is 0 for first version, 1 for immediate version
        if(!regOrImm(arg3)){ //is register
            //first version bits 4, 3, are 0. bits 2,1,0 --> SR2
            //clear bits 5, 4 and 3
            output & 0xFFC7;
            //add sr2
            output += regToDec(arg3);
        }
        else{
            //second version bits 4, 3, 2, 1, 0 are immediate
            output += 1<<5;
            //OR (set) bits 0-4 with imm
            output |= (toNum(arg3) & 0x1F);
        }
    }
    else if (id == 2) { // br
        // bits 11, 10, 9 are nzp
        output += 0b111 << 9;
        // max off 9 bits of immediate (in case negative)
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }

    }
    else if (id == 3) { // brn
                // bits 11, 10, 9 are nzp
        output += 4 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 4) { // brnz
        // bits 11, 10, 9 are nzp
        output += 6 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 5) { // brnp
        // bits 11, 10, 9 are nzp
        output += 5 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 6) { // brz
        // bits 11, 10, 9 are nzp
        output += 2 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 7) { // brzp
        // bits 11, 10, 9 are nzp
        output += 3 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 8) { // brp
        // bits 11, 10, 9 are nzp
        output += 1 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 9) { // brnzp
        // bits 11, 10, 9 are nzp
        output += 7 << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg1) & 0x1FF;
        }
    }
    else if (id == 10) { // halt
        //trap vector is first 8 bits and 0x25
        output += 0x25;
    }
    else if (id == 11) { // jmp
        // bits 8, 7, 6 are Base Register
        output += (regToDec(arg1) << 6);
        //everything else is 0;
    }
    else if (id == 12) { // jsr
        //bit 11 is set.
        output += 1 << 11;
        //first 11 bits are PCoffset, //mask off bits in case negative
        int label_address = searchSymTable(arg1);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x7FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += (toNum(arg1) & 0x7FF);
        }
    }
    else if (id == 13) { // jsrr
        // bits 8, 7, 6 are Base Register
        output += regToDec(arg1) << 6;
        //everything else is 0
    }
    else if (id == 14) { // ldb
        // bits 11, 10, 9 are DR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are BR
        output += regToDec(arg2) << 6;
        // first 6 bits are offset
        output += toNum(arg3) & 0x3F;
    }
    else if (id == 15) { // ldw
        // bits 11, 10, 9 are DR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are BR
        output += regToDec(arg2) << 6;
        // first 6 bits are offset
        output += toNum(arg3) & 0x3F;
    }
    else if (id == 16) { // lea
        // bits 11, 10, 9 is DR
        output += regToDec(arg1) << 9;
        //check if offset is a label
        int label_address = searchSymTable(arg2);
        if(label_address != -1){ //is valid symbol?
            int offset = findOffset(label_address) & 0x1FF;
            output += offset;
        }
        else{
            // max off 9 bits of immediate (in case negative)
            output += toNum(arg2) & 0x1FF;
        }

    }
    else if (id == 17) { // nop
        //output is all zero
    }
    else if (id == 18) { // not
        // bits 11, 10, 9 are DR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are SR
        output += regToDec(arg2) << 6;
        //rest are 1
        output += 0b111111;
    }
    else if (id == 19) { // ret
        // bits 8, 7, 6 are set
        output += 0b111 << 6;
    }
    else if (id == 20) { // lshf
        // bits 11, 10, 9 are DR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are SR
        output += regToDec(arg2) << 6;
        //4 bits are amount
        output += toNum(arg3) & 0xF;        
    }
    else if (id == 21) { // rshfl
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are SR
        output += regToDec(arg2) << 6;
        //4 bits are amount
        output += toNum(arg3) & 0xF;
        //bit 4 is set
        output += 0x1 << 4;
    }
    else if (id == 22) { // rshfa
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are SR
        output += regToDec(arg2) << 6;
        //4 bits are amount
        output += toNum(arg3) & 0xF;
        //bit 5, 4 is set
        output += 0x3 << 4;
    }
    else if (id == 23) { // rti
        //all zero
    }
    else if (id == 24) { // stb
        // bits 11, 10, 9 are SR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are BR
        output += regToDec(arg2) << 6;
        // first 6 bits are offset
        output += toNum(arg3) & 0x3F;
    }
    else if (id == 25) { // stw
        // bits 11, 10, 9 are SR
        output += regToDec(arg1) << 9;
        // bits 8, 7, 6 are BR
        output += regToDec(arg2) << 6;
        // first 6 bits are offset
        output += toNum(arg3) & 0x3F;        
    }
    else if (id == 26) { // trap
        //trap vector is first 8 bits
        output += toNum(arg1) & 0xFF;
    }
    else if (id == 27) { // xor
        //arg1 is bits 11, 10, 9 -->Destination Register
        output += regToDec(arg1) << 9;
        //arg2 is bits 8, 7, 6 --> Source Register 1
        output += regToDec(arg2) << 6;
        //bit 5 is 0 for first version, 1 for immediate version
        if(!regOrImm(arg3)){ //is register
            //first version bits 4, 3, are 0. bits 2,1,0 --> SR2
            //clear bits 5, 4 and 3
            output & 0xFFC7;
            //add sr2
            output += regToDec(arg3);
        }
        else{
            //second version bits 4, 3, 2, 1, 0 are immediate
            output += 1<<5;
            //OR (set) bits 0-4 with imm
            output |= (toNum(arg3) & 0x1F);
        }
    }

    //printf("output: 0x%04x\n", output); 
    return output;
}


opCode opCodeLibrary[] = {
    {"add",   0x1, 3, 0},
    {"and",   0x5, 3, 1},
    {"br",    0x0, 0, 2},
    {"brn",   0x0, 1, 3},
    {"brnz",  0x0, 1, 4},
    {"brnp",  0x0, 1, 5},
    {"brz",   0x0, 1, 6},
    {"brzp",  0x0, 1, 7},
    {"brp",   0x0, 1, 8},
    {"brnzp", 0x0, 1, 9},
    {"halt",  0xF, 0, 10},
    {"jmp",   0xC, 0, 11},
    {"jsr",   0x4, 0, 12},
    {"jsrr",  0x4, 0, 13},
    {"ldb",   0x2, 0, 14},
    {"ldw",   0x6, 0, 15},
    {"lea",   0xE, 0, 16},
    {"nop",   0x0, 0, 17},
    {"not",   0x9, 0, 18},
    {"ret",   0xC, 0, 19},
    {"lshf",  0xD, 0, 20},
    {"rshfl", 0xD, 0, 21},
    {"rshfa", 0xD, 0, 22},
    {"rti",   0x8, 0, 23},
    {"stb",   0x3, 0, 24},
    {"stw",   0x7, 0, 25},
    {"trap",  0xF, 0, 26},
    {"xor",   0x9, 0, 27},
};


int readAndParse( FILE * pInfile, char * pLine, char ** pLabel, char
	** pOpcode, char ** pArg1, char ** pArg2, char ** pArg3, char ** pArg4
	) {
	   char * lRet, * lPtr;
	   int i;
	   if( !fgets( pLine, MAX_LINE_LENGTH, pInfile ) )
		return( DONE );
	   for( i = 0; i < strlen( pLine ); i++ )
		pLine[i] = tolower( pLine[i] );
	   
           /* convert entire line to lowercase */
	   *pLabel = *pOpcode = *pArg1 = *pArg2 = *pArg3 = *pArg4 = pLine + strlen(pLine);

	   /* ignore the comments */
	   lPtr = pLine;

	   while( *lPtr != ';' && *lPtr != '\0' &&
	   *lPtr != '\n' ) 
		lPtr++;

	   *lPtr = '\0';
	   if( !(lPtr = strtok( pLine, "\t\n ," ) ) ) 
		return( EMPTY_LINE );
	   if( isOpcode( lPtr ) == -1 && lPtr[0] != '.' ) /* found a label */
	   {
		*pLabel = lPtr;
		if( !( lPtr = strtok( NULL, "\t\n ," ) ) ) return( OK );
	   }
	   
           *pOpcode = lPtr;

	   if( !( lPtr = strtok( NULL, "\t\n ," ) ) ) return( OK );
	   
           *pArg1 = lPtr;
	   
           if( !( lPtr = strtok( NULL, "\t\n ," ) ) ) return( OK );

	   *pArg2 = lPtr;
	   if( !( lPtr = strtok( NULL, "\t\n ," ) ) ) return( OK );

	   *pArg3 = lPtr;

	   if( !( lPtr = strtok( NULL, "\t\n ," ) ) ) return( OK );

	   *pArg4 = lPtr;

	   return( OK );
	}

    int isOpcode(char* code){
        for (int i = 0; i < 28; i++){
            if(!strcmp(code, (opCodeLibrary[i].opcode))){
                return 0;
            }
        }
        return -1;

    }


int toNum( char * pStr )
{
   char * t_ptr;
   char * orig_pStr;
   int t_length,k;
   int lNum, lNeg = 0;
   long int lNumLong;

   orig_pStr = pStr;
   if( *pStr == '#' )				/* decimal */
   { 
     pStr++;
     if( *pStr == '-' )				/* dec is negative */
     {
       lNeg = 1;
       pStr++;
     }
     t_ptr = pStr;
     t_length = strlen(t_ptr);
     for(k=0;k < t_length;k++)
     {
       if (!isdigit(*t_ptr))
       {
	        printf("Error: invalid decimal operand, %s\n",orig_pStr);
	        exit(4);
       }
       t_ptr++;
     }
     lNum = atoi(pStr);
     if (lNeg)
       lNum = -lNum;
 
     return lNum;
   }
   else if( *pStr == 'x' )	/* hex     */
   {
     pStr++;
     if( *pStr == '-' )				/* hex is negative */
     {
       lNeg = 1;
        pStr++;
     }
        t_ptr = pStr;
        t_length = strlen(t_ptr);
        for(k=0;k < t_length;k++)
            {
                if (!isxdigit(*t_ptr))
                    {
	                    printf("Error: invalid hex operand, %s\n",orig_pStr);
	                    exit(4);
                        }
                t_ptr++;
            }
     lNumLong = strtol(pStr, NULL, 16);    /* convert hex string into integer */
     lNum = (lNumLong > INT_MAX)? INT_MAX : lNumLong;
     if( lNeg )
       lNum = -lNum;
     return lNum;
   }
   else
   {
	printf( "Error: invalid operand, %s\n", orig_pStr);
	exit(4);  /* This has been changed from error code 3 to error code 4, see clarification 12 */
   }
}

int regToDec(char* reg){
    reg[0] = '#';
    reg[2] = '\0';
    return toNum(reg);
}

//return values:
//0 means it is register
//1 means it is immediate
int regOrImm(char* arg){
    if(arg[0] == 'r') return 0;
    else if(arg[0] == '#') return 1;
}

int searchSymTable(char* sym){

    for(int i = 0; i < numSymbols; i++){
        if(!strcmp(sym, symbolTable[i].label)){
            return symbolTable[i].address;
        }
    }
    printf("Symbol not found: %s\n", sym);
    return -1;

}

int findOffset(int address){
    //printf("Current address: %x, label address: %x\n", program_counter, address);
    int diff = address - program_counter;
    diff -= 2;
    diff/=2;

    return (address - program_counter - 2) / 2;
}