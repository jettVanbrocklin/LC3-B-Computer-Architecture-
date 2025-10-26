/***************************************************************/
/* JETT VANBROCKLIN                                            */
/* JWV493                                                      */
/*                                                             */
/*   LC-3b Simulator                                           */
/*                                                             */
/*   EE 460N                                                   */
/*   The University of Texas at Austin                         */
/*                                                             */
/***************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/***************************************************************/
/*                                                             */
/* Files:  ucode        Microprogram file                      */
/*         isaprogram   LC-3b machine language program file    */
/*                                                             */
/***************************************************************/

/***************************************************************/
/* These are the functions you'll have to write.               */
/***************************************************************/

void eval_micro_sequencer();
void cycle_memory();
void eval_bus_drivers();
void drive_bus();
void latch_datapath_values();

/***************************************************************/
/* A couple of useful definitions.                             */
/***************************************************************/
#define FALSE 0
#define TRUE  1

/***************************************************************/
/* Use this to avoid overflowing 16 bits on the bus.           */
/***************************************************************/
#define Low16bits(x) ((x) & 0xFFFF)

/***************************************************************/
/* Definition of the control store layout.                     */
/***************************************************************/
#define CONTROL_STORE_ROWS 64
#define INITIAL_STATE_NUMBER 18

/***************************************************************/
/* Definition of bit order in control store word.              */
/***************************************************************/
enum CS_BITS {                                                  
    IRD,
    COND2, COND1, COND0,
    J5, J4, J3, J2, J1, J0,
    LD_MAR,
    LD_MDR,
    LD_IR,
    LD_BEN,
    LD_REG,
    LD_CC,
    LD_PC,
    GATE_PC,
    GATE_MDR,
    GATE_ALU,
    GATE_MARMUX,
    GATE_SHF,
    PCMUX1, PCMUX0,
    DRMUX1, DRMUX0,
    SR1MUX1, SR1MUX0,
    ADDR1MUX,
    ADDR2MUX1, ADDR2MUX0,
    MARMUX,
    ALUK1, ALUK0,
    MIO_EN,
    R_W,
    DATA_SIZE,
    LSHF1,
    VECTMUX1, VECTMUX0,
    TABLEMUX,
    LD_VECT,
    Gate_VECT,
    SPMUX1, SPMUX0,
    LD_USP,
    LD_SSP,
    GATE_SP,
    PSRMUX,
    LD_PRIV,
    GATE_PSR,
    LD_ACV,
    LD_PRIORITY,
    GATE_PC_DECR,
    OP,
    ES,
/* MODIFY: you have to add all your new control signals */
    CONTROL_STORE_BITS
} CS_BITS;

/***************************************************************/
/* Functions to get at the control bits.                       */
/***************************************************************/
int GetIRD(int *x)           { return(x[IRD]); }
int GetCOND(int *x)          { return((x[COND2] << 2) + (x[COND1] << 1) + x[COND0]); }
int GetJ(int *x)             { return((x[J5] << 5) + (x[J4] << 4) +
				      (x[J3] << 3) + (x[J2] << 2) +
				      (x[J1] << 1) + x[J0]); }
int GetLD_MAR(int *x)        { return(x[LD_MAR]); }
int GetLD_MDR(int *x)        { return(x[LD_MDR]); }
int GetLD_IR(int *x)         { return(x[LD_IR]); }
int GetLD_BEN(int *x)        { return(x[LD_BEN]); }
int GetLD_REG(int *x)        { return(x[LD_REG]); }
int GetLD_CC(int *x)         { return(x[LD_CC]); }
int GetLD_PC(int *x)         { return(x[LD_PC]); }
int GetGATE_PC(int *x)       { return(x[GATE_PC]); }
int GetGATE_MDR(int *x)      { return(x[GATE_MDR]); }
int GetGATE_ALU(int *x)      { return(x[GATE_ALU]); }
int GetGATE_MARMUX(int *x)   { return(x[GATE_MARMUX]); }
int GetGATE_SHF(int *x)      { return(x[GATE_SHF]); }
int GetPCMUX(int *x)         { return((x[PCMUX1] << 1) + x[PCMUX0]); }
int GetDRMUX(int *x)         { return((x[DRMUX1] << 1) + x[DRMUX0]); }
int GetSR1MUX(int *x)        { return((x[SR1MUX1] << 1) + x[SR1MUX0]); }
int GetADDR1MUX(int *x)      { return(x[ADDR1MUX]); }
int GetADDR2MUX(int *x)      { return((x[ADDR2MUX1] << 1) + x[ADDR2MUX0]); }
int GetMARMUX(int *x)        { return(x[MARMUX]); }
int GetALUK(int *x)          { return((x[ALUK1] << 1) + x[ALUK0]); }
int GetMIO_EN(int *x)        { return(x[MIO_EN]); }
int GetR_W(int *x)           { return(x[R_W]); }
int GetDATA_SIZE(int *x)     { return(x[DATA_SIZE]); } 
int GetLSHF1(int *x)         { return(x[LSHF1]); }
int GetVECTMUX(int *x)      { return ((x[VECTMUX1] << 1) + x[VECTMUX0]); }
int GetTABLEMUX(int *x)     { return (x[TABLEMUX]); }
int GetLD_VECT(int *x)      { return x[LD_VECT]; }
int GetGATE_VECT(int *x)    { return x[Gate_VECT]; }
int GetSPMUX(int *x)        { return ((x[SPMUX1] <<1 ) + x[SPMUX0]); }
int GetLD_USP(int *x)       { return x[LD_USP]; }
int GetLD_SSP(int *x)       { return x[LD_SSP]; }
int GetGATE_SP(int *x)      { return x[GATE_SP]; }
int GetPSRMUX(int *x)       { return x[PSRMUX]; }
int GetLD_PRIV(int *x)      { return x[LD_PRIV]; }
int GetGATE_PSR(int *x)     { return x[GATE_PSR]; }
int GetLD_ACV(int *x)       { return x[LD_ACV]; }
int GetLD_PRIORITY(int *x)  { return x[LD_PRIORITY]; }
int GetGATE_PC_DECR(int *x) { return x[GATE_PC_DECR]; }
int GetOP(int *x)           { return x[OP]; }
int GetES(int *x)           { return x[ES]; }
/* MODIFY: you can add more Get functions for your new control signals */

/***************************************************************/
/* The control store rom.                                      */
/***************************************************************/
int CONTROL_STORE[CONTROL_STORE_ROWS][CONTROL_STORE_BITS];

/***************************************************************/
/* Main memory.                                                */
/***************************************************************/
/* MEMORY[A][0] stores the least significant byte of word at word address A
   MEMORY[A][1] stores the most significant byte of word at word address A 
   There are two write enable signals, one for each byte. WE0 is used for 
   the least significant byte of a word. WE1 is used for the most significant 
   byte of a word. */

#define WORDS_IN_MEM    0x08000 
#define MEM_CYCLES      5
int MEMORY[WORDS_IN_MEM][2];

/***************************************************************/

/***************************************************************/

/***************************************************************/
/* LC-3b State info.                                           */
/***************************************************************/
#define LC_3b_REGS 8

int RUN_BIT;	/* run bit */
int BUS;	/* value of the bus */

typedef struct System_Latches_Struct{

int PC,		/* program counter */
    MDR,	/* memory data register */
    MAR,	/* memory address register */
    IR,		/* instruction register */
    N,		/* n condition bit */
    Z,		/* z condition bit */
    P,		/* p condition bit */
    BEN;    /* ben register */

int READY;	/* ready bit */
  /* The ready bit is also latched as you dont want the memory system to assert it 
     at a bad point in the cycle*/

int REGS[LC_3b_REGS]; /* register file. */

int MICROINSTRUCTION[CONTROL_STORE_BITS]; /* The microintruction */

int STATE_NUMBER; /* Current State Number - Provided for debugging */ 

/* For lab 4 */
// int INTV; /* Interrupt vector register */
// int EXCV; /* Exception vector register */
// int SSP; /* Initial value of system stack pointer */
// /* MODIFY: You may add system latches that are required by your implementation */
    int PRIV,
        PRIORITY,
        //PSR,    /* PSR register */
        INT,    /* Interrupt Flag */
        ACV,    /* ACV Flag */
        VECTOR, /* Interrupt/Exception Vector */
        TABLE,  /* TRAP/Interrupt Table */
        MAR_0,   /* Mar[0] Load with ACV*/
        SSP,
        USP,
        INTV,
        EXCV;

} System_Latches;

/* Data Structure for Latch */

System_Latches CURRENT_LATCHES, NEXT_LATCHES;

/***************************************************************/
/* A cycle counter.                                            */
/***************************************************************/
int CYCLE_COUNT;

/***************************************************************/
/*                                                             */
/* Procedure : help                                            */
/*                                                             */
/* Purpose   : Print out a list of commands.                   */
/*                                                             */
/***************************************************************/
void help() {                                                    
    printf("----------------LC-3bSIM Help-------------------------\n");
    printf("go               -  run program to completion       \n");
    printf("run n            -  execute program for n cycles    \n");
    printf("mdump low high   -  dump memory from low to high    \n");
    printf("rdump            -  dump the register & bus values  \n");
    printf("?                -  display this help menu          \n");
    printf("quit             -  exit the program                \n\n");
}

/***************************************************************/
/*                                                             */
/* Procedure : cycle                                           */
/*                                                             */
/* Purpose   : Execute a cycle                                 */
/*                                                             */
/***************************************************************/
void cycle() {                                                

  eval_micro_sequencer();   
  cycle_memory();
  eval_bus_drivers();
  drive_bus();
  latch_datapath_values();

  CURRENT_LATCHES = NEXT_LATCHES;

  CYCLE_COUNT++;
}

/***************************************************************/
/*                                                             */
/* Procedure : run n                                           */
/*                                                             */
/* Purpose   : Simulate the LC-3b for n cycles.                 */
/*                                                             */
/***************************************************************/
void run(int num_cycles) {                                      
    int i;

    if (RUN_BIT == FALSE) {
	printf("Can't simulate, Simulator is halted\n\n");
	return;
    }

    printf("Simulating for %d cycles...\n\n", num_cycles);
    for (i = 0; i < num_cycles; i++) {
	if (CURRENT_LATCHES.PC == 0x0000) {
	    RUN_BIT = FALSE;
	    printf("Simulator halted\n\n");
	    break;
	}
	cycle();
    }
}

/***************************************************************/
/*                                                             */
/* Procedure : go                                              */
/*                                                             */
/* Purpose   : Simulate the LC-3b until HALTed.                 */
/*                                                             */
/***************************************************************/
void go() {                                                     
    if (RUN_BIT == FALSE) {
	printf("Can't simulate, Simulator is halted\n\n");
	return;
    }

    printf("Simulating...\n\n");
    while (CURRENT_LATCHES.PC != 0x0000)
	cycle();
    RUN_BIT = FALSE;
    printf("Simulator halted\n\n");
}

/***************************************************************/ 
/*                                                             */
/* Procedure : mdump                                           */
/*                                                             */
/* Purpose   : Dump a word-aligned region of memory to the     */
/*             output file.                                    */
/*                                                             */
/***************************************************************/
void mdump(FILE * dumpsim_file, int start, int stop) {          
    int address; /* this is a byte address */

    printf("\nMemory content [0x%0.4x..0x%0.4x] :\n", start, stop);
    printf("-------------------------------------\n");
    for (address = (start >> 1); address <= (stop >> 1); address++)
	printf("  0x%0.4x (%d) : 0x%0.2x%0.2x\n", address << 1, address << 1, MEMORY[address][1], MEMORY[address][0]);
    printf("\n");

    /* dump the memory contents into the dumpsim file */
    fprintf(dumpsim_file, "\nMemory content [0x%0.4x..0x%0.4x] :\n", start, stop);
    fprintf(dumpsim_file, "-------------------------------------\n");
    for (address = (start >> 1); address <= (stop >> 1); address++)
	fprintf(dumpsim_file, " 0x%0.4x (%d) : 0x%0.2x%0.2x\n", address << 1, address << 1, MEMORY[address][1], MEMORY[address][0]);
    fprintf(dumpsim_file, "\n");
    fflush(dumpsim_file);
}

/***************************************************************/
/*                                                             */
/* Procedure : rdump                                           */
/*                                                             */
/* Purpose   : Dump current register and bus values to the     */   
/*             output file.                                    */
/*                                                             */
/***************************************************************/
void rdump(FILE * dumpsim_file) {                               
    int k; 

    printf("\nCurrent register/bus values :\n");
    printf("-------------------------------------\n");
    printf("Cycle Count  : %d\n", CYCLE_COUNT);
    printf("PC           : 0x%0.4x\n", CURRENT_LATCHES.PC);
    printf("IR           : 0x%0.4x\n", CURRENT_LATCHES.IR);
    printf("STATE_NUMBER : 0x%0.4x\n\n", CURRENT_LATCHES.STATE_NUMBER);
    printf("BUS          : 0x%0.4x\n", BUS);
    printf("MDR          : 0x%0.4x\n", CURRENT_LATCHES.MDR);
    printf("MAR          : 0x%0.4x\n", CURRENT_LATCHES.MAR);
    printf("CCs: N = %d  Z = %d  P = %d\n", CURRENT_LATCHES.N, CURRENT_LATCHES.Z, CURRENT_LATCHES.P);
    printf("Registers:\n");
    for (k = 0; k < LC_3b_REGS; k++)
	printf("%d: 0x%0.4x\n", k, CURRENT_LATCHES.REGS[k]);
    printf("\n");

    /* dump the state information into the dumpsim file */
    fprintf(dumpsim_file, "\nCurrent register/bus values :\n");
    fprintf(dumpsim_file, "-------------------------------------\n");
    fprintf(dumpsim_file, "Cycle Count  : %d\n", CYCLE_COUNT);
    fprintf(dumpsim_file, "PC           : 0x%0.4x\n", CURRENT_LATCHES.PC);
    fprintf(dumpsim_file, "IR           : 0x%0.4x\n", CURRENT_LATCHES.IR);
    fprintf(dumpsim_file, "STATE_NUMBER : 0x%0.4x\n\n", CURRENT_LATCHES.STATE_NUMBER);
    fprintf(dumpsim_file, "BUS          : 0x%0.4x\n", BUS);
    fprintf(dumpsim_file, "MDR          : 0x%0.4x\n", CURRENT_LATCHES.MDR);
    fprintf(dumpsim_file, "MAR          : 0x%0.4x\n", CURRENT_LATCHES.MAR);
    fprintf(dumpsim_file, "CCs: N = %d  Z = %d  P = %d\n", CURRENT_LATCHES.N, CURRENT_LATCHES.Z, CURRENT_LATCHES.P);
    fprintf(dumpsim_file, "Registers:\n");
    for (k = 0; k < LC_3b_REGS; k++)
	fprintf(dumpsim_file, "%d: 0x%0.4x\n", k, CURRENT_LATCHES.REGS[k]);
    fprintf(dumpsim_file, "\n");
    fflush(dumpsim_file);
}

/***************************************************************/
/*                                                             */
/* Procedure : get_command                                     */
/*                                                             */
/* Purpose   : Read a command from standard input.             */  
/*                                                             */
/***************************************************************/
void get_command(FILE * dumpsim_file) {                         
    char buffer[20];
    int start, stop, cycles;

    printf("LC-3b-SIM> ");

    scanf("%s", buffer);
    printf("\n");

    switch(buffer[0]) {
    case 'G':
    case 'g':
	go();
	break;

    case 'M':
    case 'm':
	scanf("%i %i", &start, &stop);
	mdump(dumpsim_file, start, stop);
	break;

    case '?':
	help();
	break;
    case 'Q':
    case 'q':
	printf("Bye.\n");
	exit(0);

    case 'R':
    case 'r':
	if (buffer[1] == 'd' || buffer[1] == 'D')
	    rdump(dumpsim_file);
	else {
	    scanf("%d", &cycles);
	    run(cycles);
	}
	break;

    default:
	printf("Invalid Command\n");
	break;
    }
}

/***************************************************************/
/*                                                             */
/* Procedure : init_control_store                              */
/*                                                             */
/* Purpose   : Load microprogram into control store ROM        */ 
/*                                                             */
/***************************************************************/
void init_control_store(char *ucode_filename) {                 
    FILE *ucode;
    int i, j, index;
    char line[200];

    printf("Loading Control Store from file: %s\n", ucode_filename);

    /* Open the micro-code file. */
    if ((ucode = fopen(ucode_filename, "r")) == NULL) {
	printf("Error: Can't open micro-code file %s\n", ucode_filename);
	exit(-1);
    }

    /* Read a line for each row in the control store. */
    for(i = 0; i < CONTROL_STORE_ROWS; i++) {
	if (fscanf(ucode, "%[^\n]\n", line) == EOF) {
	    printf("Error: Too few lines (%d) in micro-code file: %s\n",
		   i, ucode_filename);
	    exit(-1);
	}

	/* Put in bits one at a time. */
	index = 0;

	for (j = 0; j < CONTROL_STORE_BITS; j++) {
	    /* Needs to find enough bits in line. */
	    if (line[index] == '\0') {
		printf("Error: Too few control bits in micro-code file: %s\nLine: %d\n",
		       ucode_filename, i);
		exit(-1);
	    }
	    if (line[index] != '0' && line[index] != '1') {
		printf("Error: Unknown value in micro-code file: %s\nLine: %d, Bit: %d\n",
		       ucode_filename, i, j);
		exit(-1);
	    }

	    /* Set the bit in the Control Store. */
	    CONTROL_STORE[i][j] = (line[index] == '0') ? 0:1;
	    index++;
	}

	/* Warn about extra bits in line. */
	if (line[index] != '\0')
	    printf("Warning: Extra bit(s) in control store file %s. Line: %d\n",
		   ucode_filename, i);
    }
    printf("\n");
}

/***************************************************************/
/*                                                             */
/* Procedure : init_memory                                     */
/*                                                             */
/* Purpose   : Zero out the memory array                       */
/*                                                             */
/***************************************************************/
void init_memory() {                                           
    int i;

    for (i=0; i < WORDS_IN_MEM; i++) {
	MEMORY[i][0] = 0;
	MEMORY[i][1] = 0;
    }
}

/**************************************************************/
/*                                                            */
/* Procedure : load_program                                   */
/*                                                            */
/* Purpose   : Load program and service routines into mem.    */
/*                                                            */
/**************************************************************/
void load_program(char *program_filename) {                   
    FILE * prog;
    int ii, word, program_base;

    /* Open program file. */
    prog = fopen(program_filename, "r");
    if (prog == NULL) {
	printf("Error: Can't open program file %s\n", program_filename);
	exit(-1);
    }

    /* Read in the program. */
    if (fscanf(prog, "%x\n", &word) != EOF)
	program_base = word >> 1;
    else {
	printf("Error: Program file is empty\n");
	exit(-1);
    }

    ii = 0;
    while (fscanf(prog, "%x\n", &word) != EOF) {
	/* Make sure it fits. */
	if (program_base + ii >= WORDS_IN_MEM) {
	    printf("Error: Program file %s is too long to fit in memory. %x\n",
		   program_filename, ii);
	    exit(-1);
	}

	/* Write the word to memory array. */
	MEMORY[program_base + ii][0] = word & 0x00FF;
	MEMORY[program_base + ii][1] = (word >> 8) & 0x00FF;
	ii++;
    }

    if (CURRENT_LATCHES.PC == 0) CURRENT_LATCHES.PC = (program_base << 1);

    printf("Read %d words from program into memory.\n\n", ii);
}

/***************************************************************/
/*                                                             */
/* Procedure : initialize                                      */
/*                                                             */
/* Purpose   : Load microprogram and machine language program  */ 
/*             and set up initial state of the machine.        */
/*                                                             */
/***************************************************************/
void initialize(char *argv[], int num_prog_files) { 
    int i;
    init_control_store(argv[1]);

    init_memory();
    for ( i = 0; i < num_prog_files; i++ ) {
	load_program(argv[i + 2]);
    }
    //CURRENT_LATCHES.Z = 1;
    CURRENT_LATCHES.STATE_NUMBER = INITIAL_STATE_NUMBER;
    memcpy(CURRENT_LATCHES.MICROINSTRUCTION, CONTROL_STORE[INITIAL_STATE_NUMBER], sizeof(int)*CONTROL_STORE_BITS);
    CURRENT_LATCHES.SSP = 0x3000; /* Initial value of system stack pointer */

    //SET PSR BIT 15 to 1 to set in USER MODE, Z = 1
    //CURRENT_LATCHES.PSR = 0x8002;
    CURRENT_LATCHES.PRIV = 1;

    NEXT_LATCHES = CURRENT_LATCHES;

    RUN_BIT = TRUE;
}

/***************************************************************/
/*                                                             */
/* Procedure : main                                            */
/*                                                             */
/***************************************************************/
int main(int argc, char *argv[]) {                              
    FILE * dumpsim_file;

    /* Error Checking */
    if (argc < 3) {
	printf("Error: usage: %s <micro_code_file> <program_file_1> <program_file_2> ...\n",
	       argv[0]);
	exit(1);
    }

    printf("LC-3b Simulator\n\n");

    initialize(argv, argc - 2);

    if ( (dumpsim_file = fopen( "dumpsim", "w" )) == NULL ) {
	printf("Error: Can't open dumpsim file\n");
	exit(-1);
    }

    while (1)
	get_command(dumpsim_file);

}

/***************************************************************/
/* Do not modify the above code, except for the places indicated 
   with a "MODIFY:" comment.

   Do not modify the rdump and mdump functions.

   You are allowed to use the following global variables in your
   code. These are defined above.

   CONTROL_STORE
   MEMORY
   BUS

   CURRENT_LATCHES
   NEXT_LATCHES

   You may define your own local/global variables and functions.
   You may use the functions to get at the control bits defined
   above.

   Begin your code here 	  			       */
/***************************************************************/


int sext(int num, int bits) {
    /* Mask num to `bits` bits then sign-extend to 16 bits */
    int mask = 1 << (bits - 1);
    int trunc = num & ((1 << bits) - 1);
    return (trunc ^ mask) - mask;
}

void eval_micro_sequencer() {

  /* 
   * Evaluate the address of the next state according to the 
   * micro sequencer logic. Latch the next microinstruction.
   */
   
  /* 
   * Evaluate the address of the next state according to the 
   * micro sequencer logic. Latch the next microinstruction.
   */

   /*
    * To determine the next state, use IRD, Condition signals, and J.
    * That means that based on the current microinstruction in CURRENT_LATCHES, I need
    * to replicate the microsequencer in the addendum.
    */

    /*
     * Therefore, I need to AND the "condition bit combos" to BEN, R, and IR[11].
     * Then, I need to or them with the firs 3 bits of J, and then put that on a
     * 6 bit bus to a mux controlled by IRD. the other mux value will be the opcode zext to 6 bits.
     * That value is the address of the next state!
     */

    // Create busses and local variables to keep clean.
    int op_bus = 0; //op-code ZEXT to 6 bits (just equal to opcode)

    int branch; //eval'ed BEN & Cond1 & !Cond0
    int ready; //eval'ed R & !Cond1 & Cond0
    int addr_mode; //eval'ed IR[11] & Cond1 & Cond0
    int priviledge;
    int interrupt;
    int accessViolation;

    int IRD = GetIRD(CURRENT_LATCHES.MICROINSTRUCTION);
    int loc_cond = GetCOND(CURRENT_LATCHES.MICROINSTRUCTION);

    int next_state = 0;
    int j = GetJ(CURRENT_LATCHES.MICROINSTRUCTION);

    int BEN = CURRENT_LATCHES.BEN;
    int IR_11 = (CURRENT_LATCHES.IR & 0x0800) >> 11; //moves IR[11] into first bit
    int R = CURRENT_LATCHES.READY;
    //int PSR_15 = (CURRENT_LATCHES.PSR && 0x8000) >> 15;
    int PSR_15 = CURRENT_LATCHES.PRIV;
    int INT = (CURRENT_LATCHES.INT);
    int ACV = (CURRENT_LATCHES.ACV);

    // now, lets start using the gathered values to evaluate next state!

    ready = (loc_cond == 1) && R;
    branch = (loc_cond == 2) && BEN;
    addr_mode = (loc_cond == 3) && IR_11;
    priviledge = (loc_cond == 4) && PSR_15;
    interrupt = (loc_cond == 5) && INT;
    accessViolation = (loc_cond == 6) && ACV;



    // J[2] = J[2] || branch;
    // J[1] = J[1] || ready;
    // J[0] = J[0] || addr_mode;
    j = j | (((accessViolation & 0x1) << 5)
          | ((interrupt & 0x1) << 4)
          | ((priviledge & 0x1) << 3)
          | ((branch & 0x1) << 2)
          | ((ready & 0x1) << 1)
          | (addr_mode & 0x1)); // or's j with branch'ready'addr_mode
    j &= 0x3F;

    if(interrupt){
        //printf("Interrupt\n");
        NEXT_LATCHES.INT = 0;
    }
    if(accessViolation){
        //printf("ACK ACV, Setting it to 0\n");
        NEXT_LATCHES.ACV = 0;
    }
    //printf("CURRENT PRIVILEGE = %d\n", CURRENT_LATCHES.PRIV);

    //op_bus = 0x3F & ((CURRENT_LATCHES.IR & 0xF000) >> 12); // puts opcode on op_bus
    int left_side = 0;
    if(IRD == 1){ // takes left side
        if(GetES(CURRENT_LATCHES.MICROINSTRUCTION)){
            if((CURRENT_LATCHES.MAR & 0x1) == 1){
                //printf("UNALIGNED: Cycle %d\n", CYCLE_COUNT);
                left_side = 58; //unaligned
            }
            else{
                if((CURRENT_LATCHES.IR & 0x1000) >> 12){
                    left_side = 23;
                }
                else{
                    left_side = 25;
                }
            }
        }
        else{
            if(CURRENT_LATCHES.ACV){
                NEXT_LATCHES.ACV = 0;
                left_side = 60; //exception
            }
            else{
                if(GetOP(CURRENT_LATCHES.MICROINSTRUCTION)){
                    int stmux = ((CURRENT_LATCHES.IR & 0x4000) >> 13) + ((CURRENT_LATCHES.IR & 0x1000) >> 12);
                    switch (stmux){
                        case 0:
                            left_side = 29;
                            break;
                        case 1:
                            left_side = 24;
                            break;
                        case 2:
                            left_side = 57;
                            break;
                        case 3:
                            left_side = 57;
                            break;
                    }
                }
                else{
                    //opcode
                    left_side = 0x3F & ((CURRENT_LATCHES.IR & 0xF000) >> 12); // puts opcode on left side
                    if(left_side == 8){
                        //printf("RTI: cylces = %d\n", CYCLE_COUNT);
                    }
                    //printf("left_side = %d\n", left_side);
                    if(left_side == 10 || left_side == 11) printf("INVALID OPCODE\n");
                }
            }
        }
        // next_state = op_bus;
        // if((op_bus & 0x3F) == 10 || (op_bus & 0x3F) == 11){
        //     NEXT_LATCHES.ACV = 1;
        // }
        next_state = left_side;
    }
    else{ //takes J_bus
        next_state = j;
    }

    //Now I need to latch the next micro-instruction using the control_store

    
    for(int i = 0; i<CONTROL_STORE_BITS; i++){
        NEXT_LATCHES.MICROINSTRUCTION[i] = CONTROL_STORE[next_state][i]; // next_state contains the row of the control_store, they both range from 0-37;
    }
    //printf("CURRENT STATE = %d\n", CURRENT_LATCHES.STATE_NUMBER);
    //printf("NEXT STATE = %d\n", next_state);
    //printf("CURREN PSR_15 = %d\n", CURRENT_LATCHES.PRIV);
    NEXT_LATCHES.STATE_NUMBER = next_state;

    if(next_state == 10 || next_state == 11){
        //printf("XXXXXXXXXXXXXXXXXXXXXXXXXXXX INVALID OPCODE XXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n");
        
    }


}

int memen_cycle = 0;
int memen_cycle_int = 0;
void cycle_memory() {
  /* 
   * This function emulates memory and the WE logic. 
   * Keep track of which cycle of MEMEN we are dealing with.  
   * If fourth, we need to latch Ready bit at the end of 
   * cycle to prepare microsequencer for the fifth cycle.  
   */

   memen_cycle_int+=1;
   if(memen_cycle_int == 300){
    NEXT_LATCHES.INT = 1;
    NEXT_LATCHES.INTV = 0x01;
   }

    int mio_en = GetMIO_EN(CURRENT_LATCHES.MICROINSTRUCTION);

    if(mio_en){
        memen_cycle++;
        NEXT_LATCHES.READY = 0;
        if(memen_cycle == 4){
            NEXT_LATCHES.READY = 1;
            memen_cycle = 0;
        }
    }
    else{
        memen_cycle = 0;
    }

   /*do you also latch memory?
      *well you load MDR with what you read
      * it would make sense to check if the read is ready, or to write if it says to write.
      */
    
    //also need to account for R.W, Data_size.
     int read_write = GetR_W(CURRENT_LATCHES.MICROINSTRUCTION);
     int data_size = GetDATA_SIZE(CURRENT_LATCHES.MICROINSTRUCTION);
     
    //need PSR15 to check if any memory accesses are illegal
    //int PSR_15 = (CURRENT_LATCHES.PSR & 0x8000) >> 15;
    int PSR_15 = CURRENT_LATCHES.PRIV;
    int set_acv = GetLD_ACV(CURRENT_LATCHES.MICROINSTRUCTION);

    //if "set acv" I need to check the 0th bit of

      
    // first I should check if I need to write. If not, I can check if a read is valid.
    // first I should check if I need to write. If not, I can check if a read is valid.
     if(read_write == 1){ // Write
        if((CURRENT_LATCHES.READY == 1) && mio_en){
            if(data_size == 0){ //byte
                //Need to check if Mar[0] is 0,1
                if((CURRENT_LATCHES.MAR & 0x01) == 1){ //odd address
                    // WE1, Most significant byte
                    //printf("Store: 0x%04X   IN: 0x%04X\n", CURRENT_LATCHES.MDR & 0x00FF, CURRENT_LATCHES.MAR);
                    //printf("WRITE:  0x%04X  TO: 0x%04X\n",CURRENT_LATCHES.MDR & 0xFF00, CURRENT_LATCHES.MAR);
                    MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] = Low16bits(((CURRENT_LATCHES.MDR & 0xFF00) >> 8)); //puts the first byte of MDR into memory location

                }
                else{ //even address
                    // WE0
                    //printf("WRITE:  0x%04X  TO:     0x%04X\n",CURRENT_LATCHES.MDR & 0x00FF, CURRENT_LATCHES.MAR);
                    MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] = Low16bits((CURRENT_LATCHES.MDR & 0x00FF));
                }
            }
            else{ // Word
                    // WE0 and WE1, 
                    //printf("WRITE:  0x%04X  IN:     0x%04X\n", CURRENT_LATCHES.MDR & 0xFFFF, CURRENT_LATCHES.MAR);
                    MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] = Low16bits((CURRENT_LATCHES.MDR & 0x00FF));
                    MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] = Low16bits((CURRENT_LATCHES.MDR & 0xFF00) >> 8);
            }
        }
        //Check Data_size
     }
     else{ // Read
        if((CURRENT_LATCHES.READY == 1) && mio_en){ // Ready to Read
            //MDR = MEMORY[MAR];
            //For a byte read, mdr is loaded as usual, then logic is used to determine what byte goes into a reg
            NEXT_LATCHES.MDR = MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] + (MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] << 8);
            //printf("READ:   0x%04X  FROM:   0x%04X\n", NEXT_LATCHES.MDR, CURRENT_LATCHES.MAR);
            NEXT_LATCHES.READY = 0;
        }
     }

    }

int gate_PC_input = 0;
int gate_ALU_input = 0;
int gate_MARMUX_input = 0;
int gate_SHF_input = 0;
int gate_MDR_input = 0;

int gate_SP_input = 0;
int gate_PSR_input = 0;
int gate_VECTOR_input = 0;
int gate_PC_DEC_input = 0;

void eval_bus_drivers() {

  /* 
   * Datapath routine emulating operations before driving the bus.
   * Evaluate the input of tristate drivers 
   *             Gate_MARMUX,
   *		 Gate_PC,
   *		 Gate_ALU,
   *		 Gate_SHF,
   *		 Gate_MDR.
   */    

    //printf("Evaluating Bus Drivers\n");
  /* 
   * Datapath routine emulating operations before driving the bus.
   * Evaluate the input of tristate drivers 
   *             Gate_MARMUX,
   *		 Gate_PC,
   *		 Gate_ALU,
   *		 Gate_SHF,
   *		 Gate_MDR.
   */    

   /*
    * It is my understanding that this function evaluates the values that will be passed through the tri-state buffers onto the bus.
    * Thus, I need to evaluate based on Microcode
    * For instance, Gate_PC, PC is already Evaluated
    * However, For Gate_MARMUX, I need to determine what value is passing through MARMUX, then evaluate that value.
    * (It could be an 8 bit ZEXT and LSHFT, or it could be something from the adder)
    * After typing it out, this function feels much more clear, love to see it.
    */

    /* 
     * I want to go in the order it was listed above to stay organized.
     */

    /*
     * So first: Gate_MARMUX
     * if MARMUX == 0, 7.0 bits, if MARMUX == 1, Adder
     * if Adder, determine what ADDR2MUX is passing through, then left shift if needed.
     * That value will be added to the output of ADDr1MUX; which will either be SR1 if ADDR1MUX == 1, or PC if ADDR1MUX == 0;
     * SR1MUX will pass REG[IR[11:9]] if 0, and REG[IR[8:6]] if 1 
     */

     if(GetGATE_MARMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ // need to set input
        if((GetMARMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1)){ // adder
            int add1 = 0;
            int add2 = 0;
            int leftShift = GetLSHF1(CURRENT_LATCHES.MICROINSTRUCTION);
            int loc_ADDR2MUX = GetADDR2MUX(CURRENT_LATCHES.MICROINSTRUCTION);
            int loc_ADDR1MUX = GetADDR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
            int loc_SR1MUX = GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
            switch(loc_ADDR2MUX){
                case 0: //ZERO
                    add2 = 0;
                    break;
                case 1: //offset6
                    add2 = sext((CURRENT_LATCHES.IR & 0x003F), 6);
                    if(leftShift) add2 = add2 << 1;
                    break;
                case 2: //PCoffset9
                    add2 = sext(CURRENT_LATCHES.IR & 0x01FF, 9);
                    if(leftShift) add2 = add2 << 1;
                    break;
                case 3: //PCoffset11
                    add2 = sext(CURRENT_LATCHES.IR & 0x07FF, 11);
                    if(leftShift) add2 = add2 << 1;
                    break;
            }
            if(loc_ADDR1MUX == 1){ // REGS[SR1]
                if(loc_SR1MUX == 1){ //IR[8:6]
                    int reg = (CURRENT_LATCHES.IR & 0x01C0) >> 6; //moves SR1 to 0 bit
                    add1 = CURRENT_LATCHES.REGS[reg];
                }
                else if(loc_SR1MUX == 2){ // R6
                    add1 = CURRENT_LATCHES.REGS[6];
                }
                else{ //IR[11:9]
                    int reg = (CURRENT_LATCHES.IR & 0x0E00) >> 9; //moves SR1 to 0 bit
                    add1 = CURRENT_LATCHES.REGS[reg];
                }
            } 
            else{ // PC
                add1 = CURRENT_LATCHES.PC;
            }
            gate_MARMUX_input = Low16bits(add1 + add2);
        }
        else{ // 7.0 ZEXT and LSHFT
            gate_MARMUX_input = Low16bits((CURRENT_LATCHES.IR & 0x00FF) << 1); //should automatically be zero extended.
        }
     }
     else{ // if gate_MARMUX == 0 (won't be used)
        gate_MARMUX_input = 0;
     }




     /*
      * Gate_PC
      * Very Simple, it will just be PC
      */
      if(GetGATE_PC(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        gate_PC_input = CURRENT_LATCHES.PC;
      }
      else{ //not used
        gate_PC_input = 0;
      }


      /*
      * Gate_ALU
      * ALUK: 
      *     00: ADD A and B
      *     01: AND A and B
      *     10: XOR A and B
      *     11: Pass A
      *
      *     'A' can either be REG[IR[11:9]] if SR1MUX == 0, or REG[IR[8:6]] if SR1MUX == 1; //and now it can be R6 if SR1MUX == 2
      *     'B' can either be SR2_OUT or IMM (IR[4:0]);
      * ALUK and SR2MUX is controlled by the control block
      *     ALUK is ADD for the ADD instruction
      *     ALUK is AND for the AND instruction
      *     ALUK is XOR for the XOR instruction
      *     ALUK is PASS A for STW and STB
      */

      if(GetGATE_ALU(CURRENT_LATCHES.MICROINSTRUCTION)){
        int ALUK = GetALUK(CURRENT_LATCHES.MICROINSTRUCTION);
        int A = 0;
        int B = 0;
        //lets first find A
        int SR1MUX = GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
        if(SR1MUX == 1){ // REG[IR[8:6]];
            int reg = (CURRENT_LATCHES.IR >> 6) & 0x7;
            A = Low16bits(CURRENT_LATCHES.REGS[reg]);
        }
        else if(SR1MUX == 2){ // R6
            A = Low16bits(CURRENT_LATCHES.REGS[6]);
        }
        else{ // REG[IR[11:9]]
            int reg = (CURRENT_LATCHES.IR >> 9) & 0x07;
            A = Low16bits(CURRENT_LATCHES.REGS[reg]);
        }
        //now check what ALU is doing
        if(ALUK == 3){ //STB or STW, PASS A
            gate_ALU_input = Low16bits(A);
        }
        else{
            if(((CURRENT_LATCHES.IR & 0x20) >> 5) == 1){ //bit 5 is set, imm. I know the shift isn't necessary
                B = sext(CURRENT_LATCHES.IR & 0x1F, 5);
            }
            else{
                int reg = CURRENT_LATCHES.IR & 0x07;
                B = Low16bits(CURRENT_LATCHES.REGS[reg]);
            }
            switch(ALUK){
                case 0: //add
                    gate_ALU_input = Low16bits(A + B);
                    break;
                case 1: //and
                    gate_ALU_input = Low16bits(A & B);
                    break;
                case 2: //XOR
                    gate_ALU_input = Low16bits(A ^ B);
                    break;
            }
        }  
      }
      else{ // not used
        gate_ALU_input = 0;
      }


      /*
       * Gate_SHF
       * SHF takes in IR[5:0]. IR[5:4] determines if it is Left shift, Logical Right shift, or Arithmatic Right Shift
       * IR[4] = 0, LShf; IR[5:4] = 01, Logical RShf; IR[5:4] = 11, Arith RShf
       * Takes in Reg[IR[11:9]] if SR1MUX = 0; Reg[IR[8:6]] if SR1MUX = 1;
       */

    if(GetGATE_SHF(CURRENT_LATCHES.MICROINSTRUCTION) == 1){

        //determine what is being shifted
        int value = 0;
        int loc_SR1MUX = GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
        if(loc_SR1MUX == 1){ //IR[8:6]
            int reg = ( CURRENT_LATCHES.IR & 0x01C0 ) >> 6;
            value = Low16bits(CURRENT_LATCHES.REGS[reg]);
        }
        else if(loc_SR1MUX == 2){ // R6
            value = Low16bits(CURRENT_LATCHES.REGS[6]);
        }
        else{ //IR[11:9]
            int reg = (CURRENT_LATCHES.IR & 0x0E00) >> 9;
            value = Low16bits(CURRENT_LATCHES.REGS[reg]);
        }

        int type_of_shift = (CURRENT_LATCHES.IR & 0x30) >> 4;
        int amount = CURRENT_LATCHES.IR & 0x0F;
        switch(type_of_shift){
            case 0: //left shift
                gate_SHF_input = Low16bits(value << amount);
                break;
            case 1: //logical right shift
                gate_SHF_input = Low16bits(value >> amount);
                break;
            case 3: //Arithmatic right shift
                for(int i = 0; i < amount; i++){
                    //check 16th bit, if high, shift right and set high bit. if low just shift right
                    if((value & 0x8000)){
                        value = value >> 1; //shift right
                        value = value | 0x8000; // set the high bit
                    }
                    else{
                        value = value >> 1; //just shift right, no set;
                    }
                }
                gate_SHF_input = Low16bits(value);
                break;
        }
    }
    else{ // not used
        gate_SHF_input = 0;
    }


      /*
      * Gate_MDR
      * Data_size and MAR[0]
      * If Data_size == 1, size is WORD. MAR[0] should always be 0, no misaligned accesses
      * if Data_size == 0, size is Byte. MAR[0] == 0, do nothing. MAR[0] == 1, Shift right logically 8 bits.
      */

      if(GetGATE_MDR(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        int MDR = CURRENT_LATCHES.MDR;
        if(GetDATA_SIZE(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ // WORD
            gate_MDR_input = Low16bits(MDR);
        }
        else{ // BYTE
            if((CURRENT_LATCHES.MAR & 0x01) == 1){
                gate_MDR_input = Low16bits(sext((MDR >> 8) & 0xFF, 8));
            }
            else{
                gate_MDR_input = Low16bits(sext(MDR & 0xFF, 8));
            }
        }
      }
      else{ // not used
        gate_MDR_input = 0;
      }

      if(GetGATE_SP(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        int spmux = GetSPMUX(CURRENT_LATCHES.MICROINSTRUCTION);
        int SR1MUX = GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
        switch (spmux){
            case 0: //USP
                gate_SP_input = CURRENT_LATCHES.USP;
                break;
            case 1: //+2
                switch (SR1MUX){
                    case 0: //11:9
                        gate_SP_input = CURRENT_LATCHES.REGS[(CURRENT_LATCHES.IR & 0x0E00) >> 9] + 2;
                        break;
                    case 1: //8:6
                       gate_SP_input = CURRENT_LATCHES.REGS[(CURRENT_LATCHES.IR & 0x01C0) >> 6] + 2; 
                       break;
                    case 2: //R6
                        gate_SP_input = CURRENT_LATCHES.REGS[6] + 2;
                        break;
                }
                break;
            case 2: //-2
                switch (SR1MUX){
                    case 0: //11:9
                        gate_SP_input = CURRENT_LATCHES.REGS[(CURRENT_LATCHES.IR & 0x0E00) >> 9] - 2;
                        break;
                    case 1: //8:6
                       gate_SP_input = CURRENT_LATCHES.REGS[(CURRENT_LATCHES.IR & 0x01C0) >> 9] - 2; 
                       break;
                    case 2: //R6
                        gate_SP_input = CURRENT_LATCHES.REGS[6] - 2;
                        break;
                }
                break;
            case 3: //SSP
                gate_SP_input = CURRENT_LATCHES.SSP;
                break;
        }
      }


      if(GetGATE_PSR(CURRENT_LATCHES.MICROINSTRUCTION)){
        gate_PSR_input = (CURRENT_LATCHES.PRIV << 15) + (CURRENT_LATCHES.PRIORITY << 8) + (CURRENT_LATCHES.N << 2) + (CURRENT_LATCHES.Z << 1) + CURRENT_LATCHES.P;
        //printf("PUTTING PSR ON BUS: 0x%04X\n", gate_PSR_input);
      }

      if(GetGATE_VECT(CURRENT_LATCHES.MICROINSTRUCTION)){
        gate_VECTOR_input = CURRENT_LATCHES.VECTOR + (CURRENT_LATCHES.TABLE << 8);
      }

      if(GetGATE_PC_DECR(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        gate_PC_DEC_input = CURRENT_LATCHES.PC - 2;
      }






}


void drive_bus() {

  /* 
   * Datapath routine for driving the bus from one of the 5 possible 
   * tristate drivers. 
   */       
   
    //printf("Driving Bus\n");
  /* 
   * Datapath routine for driving the bus from one of the 5 possible 
   * tristate drivers. 
   */       
   /*
    * Should just be if statements that determines which gate to "open"
    * Technically, only one gate input should be a non-zero number, so I could just or all the gate inputs and put it on the bus
    * however, that would get confusing to debug.
    */

    if(GetGATE_MARMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_MARMUX_input);
    }
    else if(GetGATE_PC(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_PC_input);
    }
    else if(GetGATE_ALU(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_ALU_input);
    }
    else if(GetGATE_SHF(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_SHF_input);
    }
    else if(GetGATE_MDR(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_MDR_input);
    }
    else if(GetGATE_SP(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_SP_input);
    }
    else if(GetGATE_PC_DECR(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_PC_DEC_input);
    }
    else if(GetGATE_PSR(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_PSR_input);
    }
    else if(GetGATE_VECT(CURRENT_LATCHES.MICROINSTRUCTION) == 1){
        BUS = Low16bits(gate_VECTOR_input);
    }


}


int find_offset_pc();

void latch_datapath_values() {
    //printf("Latching Datapath Values\n");
  /* 
   * Datapath routine for computing all functions that need to latch
   * values in the data path at the end of this cycle.  Some values
   * require sourcing the bus; therefore, this routine has to come 
   * after drive_bus.
   */       

   /*
    * This function seems fun
    * I need to put all the values that need to go into registers, into registers.
    * Here is a list of possible Loads:
    *       * MAR
    *       * MDR
    *       * IR
    *       * BEN
    *       * REG
    *       * CC
    *       * PC
    *       * Anything going into Memory
    */

    /*
     * To be more specific, I need to read the current ucode signals and determine what I need to load into each register.
     * I also just realized, by "latching" they are referring to the variables in the latch, which will make things more clear.
     */

     //Lets get local variables that determine what I need to latch this cycle.
     int load_mar = GetLD_MAR(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_mdr = GetLD_MDR(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_ir = GetLD_IR(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_ben = GetLD_BEN(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_reg = GetLD_REG(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_cc = GetLD_CC(CURRENT_LATCHES.MICROINSTRUCTION);
     int load_pc = GetLD_PC(CURRENT_LATCHES.MICROINSTRUCTION);

     //also need to account for R.W, Data_size.
     int read_write = GetR_W(CURRENT_LATCHES.MICROINSTRUCTION);
     int data_size = GetDATA_SIZE(CURRENT_LATCHES.MICROINSTRUCTION);

     int mio_en = GetMIO_EN(CURRENT_LATCHES.MICROINSTRUCTION);

     int set_acv = GetLD_ACV(CURRENT_LATCHES.MICROINSTRUCTION);

     //now, based off each load register, determine the value. If it is bus, value was previously done

     //At the start, I should load Next_Latches with all current latch values
     //this would allow me to overwrite all the values that need new.


     //load_mar
     if(load_mar == 1){ //loading mar
        NEXT_LATCHES.MAR = BUS;
     }
     else{
        NEXT_LATCHES.MAR = CURRENT_LATCHES.MAR;
     }
     if(load_mdr == 1){
        // Check if Mio_EN is 0, then it is taking from bus
        if(mio_en == 0){ //mdr is taking from bus
            //check data size, if byte, load BUS[7:0] into both byte of MDR
            if(data_size == 0){ //byte
                if(CURRENT_LATCHES.MAR & 0x01){
                    NEXT_LATCHES.MDR = Low16bits((BUS & 0x00FF) << 8); // MDR = BUS[7:0]'0[7:0]
                }
                else{
                    NEXT_LATCHES.MDR = Low16bits((BUS & 0x00FF));
                }
                //printf("LOADING MDR BYTE with 0x%04X\n", Low16bits(BUS));
            }
            else{ // word
                //printf("LOADING MDR with 0x%04X\n", Low16bits(BUS));
                NEXT_LATCHES.MDR = Low16bits(BUS);
            }
        }
     }
     else{
        NEXT_LATCHES.MDR = CURRENT_LATCHES.MDR;
     }
     if(load_ir){
        NEXT_LATCHES.IR = BUS;

     }
     else{
        NEXT_LATCHES.IR = CURRENT_LATCHES.IR;
     }
     if(load_ben){
        //compare current IR[11:9] to the current CC (condition codes)
        // int N = CURRENT_LATCHES.N;
        // int Z = CURRENT_LATCHES.Z;
        // int P = CURRENT_LATCHES.P;
        int N = CURRENT_LATCHES.N;
        int Z = CURRENT_LATCHES.Z;
        int P = CURRENT_LATCHES.P;
        NEXT_LATCHES.BEN = (((CURRENT_LATCHES.IR >> 11) & 0x01) & N) ||
                (((CURRENT_LATCHES.IR >> 10) & 0x01) & Z) ||
                (((CURRENT_LATCHES.IR >> 9) & 0x01) & P);
     }
     else{
        NEXT_LATCHES.BEN = CURRENT_LATCHES.BEN;
     }
     if(load_reg){
        //depends on DRMUX
        if(GetDRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 0){ // IR[11:9]
            int reg = (CURRENT_LATCHES.IR >> 9) & 0x7;
            for(int i = 0; i < LC_3b_REGS; i++) NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
            NEXT_LATCHES.REGS[reg] = BUS;
        }
        if(GetDRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ // R7
            for(int i = 0; i < LC_3b_REGS; i++){
                NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
            }
            NEXT_LATCHES.REGS[7] = BUS;
        }
        if(GetDRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 2){ //R6
           for(int i = 0; i < LC_3b_REGS; i++){
                NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
            }
            NEXT_LATCHES.REGS[6] = BUS;
        }
     }
     else{
        for(int i = 0; i < LC_3b_REGS; i++){
            NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
        }
     }
     if(load_cc){
        if(GetPSRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ // load from bus
            //condition codes
            // NEXT_LATCHES.PSR &= 0xFFF8;
            // NEXT_LATCHES.PSR |= Low16bits(BUS & 0x07);
            NEXT_LATCHES.N = (BUS & 0x04) >> 2;
            NEXT_LATCHES.Z = (BUS & 0x02) >> 1;
            NEXT_LATCHES.P = BUS & 0x01;
        }
        else{
            int bus_MSB = (BUS >> 15) & 0x01;
            if(bus_MSB == 1){
                NEXT_LATCHES.N = 1;
                NEXT_LATCHES.Z = 0;
                NEXT_LATCHES.P = 0;
                // NEXT_LATCHES.PSR & 0xFFF8;
                // NEXT_LATCHES.PSR |= 0x4;
            }
            else if(BUS == 0){
                NEXT_LATCHES.N = 0;
                NEXT_LATCHES.Z = 1;
                NEXT_LATCHES.P = 0;
                // NEXT_LATCHES.PSR & 0xFFF8;
                // NEXT_LATCHES.PSR |= 0x2;
            }
            else{
                NEXT_LATCHES.N = 0;
                NEXT_LATCHES.Z = 0;
                NEXT_LATCHES.P = 1;
                // NEXT_LATCHES.PSR & 0xFFF8;
                // NEXT_LATCHES.PSR |= 0x1;
            }
        }
    }
    else{
        NEXT_LATCHES.N = CURRENT_LATCHES.N;
        NEXT_LATCHES.Z = CURRENT_LATCHES.Z;
        NEXT_LATCHES.P = CURRENT_LATCHES.P;
        //NEXT_LATCHES.PSR |= CURRENT_LATCHES.PSR & 0x7; // sets NZP to NZP next
    }
     if(load_pc){ // depends on PCMUX
        int pc_mux = GetPCMUX(CURRENT_LATCHES.MICROINSTRUCTION);
        switch (pc_mux){
            case 0:
                NEXT_LATCHES.PC = CURRENT_LATCHES.PC + 2;
                break;
            case 1:
                NEXT_LATCHES.PC = BUS;
                break;
            case 2:
                NEXT_LATCHES.PC = find_offset_pc();
                break;
        }
        // printf("NEW PC = 0x%04X\n", NEXT_LATCHES.PC);
     }
     else{
        NEXT_LATCHES.PC = CURRENT_LATCHES.PC;
        // printf("NEW PC = 0x%04X\n", NEXT_LATCHES.PC);
     }


     //user stack
     if(GetLD_USP(CURRENT_LATCHES.MICROINSTRUCTION)){
        NEXT_LATCHES.USP = CURRENT_LATCHES.REGS[6]; //only ever loads from R6
     }
     else{
        NEXT_LATCHES.USP = CURRENT_LATCHES.USP;
     }


     //superviser stack
     if(GetLD_SSP(CURRENT_LATCHES.MICROINSTRUCTION)){
        NEXT_LATCHES.SSP = CURRENT_LATCHES.REGS[6];
     }
     else{
        NEXT_LATCHES.SSP = CURRENT_LATCHES.SSP;
     }


     //priviledge
     if(GetLD_PRIV(CURRENT_LATCHES.MICROINSTRUCTION)){
        if(GetPSRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 0){ // if 1, from bus
            //printf("CLEARING PRIVILEGE BIT---------\n");
            NEXT_LATCHES.PRIV = 0; //clear bit 15
        }
        else{
             //Priv
            NEXT_LATCHES.PRIV = (BUS & 0x8000) >> 15;
        }
     }
     else{
        NEXT_LATCHES.PRIV = CURRENT_LATCHES.PRIV;
     }



     //priority
     if(GetLD_PRIORITY(CURRENT_LATCHES.MICROINSTRUCTION)){
        if(GetPSRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 0){ //if 1, from bus
            // NEXT_LATCHES.PSR &= 0xF8FF;
            // NEXT_LATCHES.PSR |= (CURRENT_LATCHES.PSR & 0x0700); // bits 10:8
            NEXT_LATCHES.PRIORITY = CURRENT_LATCHES.PRIORITY;
        }
        else{
            //priority
            // NEXT_LATCHES.PSR &= 0xF8FF;
            // NEXT_LATCHES.PSR |= Low16bits(BUS & 0x0700);
            NEXT_LATCHES.PRIORITY = (BUS & 0x0700);
        }
     }
     else{
        NEXT_LATCHES.PRIORITY = CURRENT_LATCHES.PRIORITY;
     }



     //vector table
     if(GetLD_VECT(CURRENT_LATCHES.MICROINSTRUCTION)){
        if(GetTABLEMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 0){ //if 1 it is from bus
        int vm = GetVECTMUX(CURRENT_LATCHES.MICROINSTRUCTION);
        switch (vm){
            case 0: //INTV
                NEXT_LATCHES.VECTOR = NEXT_LATCHES.INTV << 1;
                break;
            case 1: //0x02
                NEXT_LATCHES.EXCV = 0x02;
                NEXT_LATCHES.VECTOR = NEXT_LATCHES.EXCV << 1;
                break;
            case 2: //0x03
                NEXT_LATCHES.EXCV = 0x03;
                NEXT_LATCHES.VECTOR = NEXT_LATCHES.EXCV << 1;
                break;
            case 3: //0x04
                NEXT_LATCHES.EXCV = 0x04;
                NEXT_LATCHES.VECTOR = NEXT_LATCHES.EXCV << 1;
                break;
        }
        NEXT_LATCHES.TABLE = 0x02;
        }
        else{ //from bus
            NEXT_LATCHES.VECTOR = Low16bits(BUS);
            NEXT_LATCHES.TABLE = 0;
        }
        //printf("TABLE VECTOR == 0x%04X\n", (NEXT_LATCHES.TABLE << 8) + NEXT_LATCHES.VECTOR);
     }
     else{
        NEXT_LATCHES.VECTOR = CURRENT_LATCHES.VECTOR;
        NEXT_LATCHES.TABLE = CURRENT_LATCHES.TABLE;
     }
     if(set_acv){ //need to set acv
        //check MAR to make sure that it is not an out of bounds access
        //printf("GETS HERE, MAR = 0x%04X\n", BUS);
        if(CURRENT_LATCHES.PRIV == 1){ //user mode
            if(BUS < 0x3000){ //out of bounds
                //printf("XXXXXXXXX ACV TRIGGERED XXXXXXXXX CYCLE %d\n", CYCLE_COUNT);
                NEXT_LATCHES.ACV = 1;
            }
        }
    }
    // else{
    //     NEXT_LATCHES.ACV = CURRENT_LATCHES.ACV;
    // }
}

int find_offset_pc(){
    int add1 = 0;
    int add2 = 0;

    int IR = CURRENT_LATCHES.IR;

    //signals
    int loc_ADDR2MUX = GetADDR2MUX(CURRENT_LATCHES.MICROINSTRUCTION);
    int loc_ADDR1MUX = GetADDR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
    int loc_SR1MUX = GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION);
    int left_shift = GetLSHF1(CURRENT_LATCHES.MICROINSTRUCTION);

    switch(loc_ADDR2MUX){
        case 0:
            add2 = 0;
            break;
        case 1:
            add2 = sext(IR & 0x3F, 6);
            break;
        case 2:
            add2 = sext(IR & 0x1FF, 9);
            break;
        case 3:
            add2 = sext(IR & 0x7FF, 11);
            break;
    }

    if(left_shift){
        add2 = Low16bits(add2 << 1);
    }
    switch(loc_ADDR1MUX){
        case 0:
            add1 = CURRENT_LATCHES.PC;
            break;
        case 1:
            if(loc_SR1MUX == 0){ //IR[11:9]
                add1 = CURRENT_LATCHES.REGS[(IR >> 9) & 0x7];
            }
            else if(loc_SR1MUX == 2){ // R6
                add1 = CURRENT_LATCHES.REGS[6];
            }
            else{
                add1 = CURRENT_LATCHES.REGS[(IR >> 6) & 0x7];
            }
            break;
    }
    return Low16bits(add1 + add2);

}
