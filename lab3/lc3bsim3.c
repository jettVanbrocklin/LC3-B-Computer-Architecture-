/*
    Jett Vanbrocklin
    JWV493
*/

/***************************************************************/
/*                                                             */
/*   LC-3b Simulator                                           */
/*                                                             */
/*   EE 460N                                                   */
/*   The University of Texas at Austin                         */
/*                                                             */
/***************************************************************/

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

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
    COND1, COND0,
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
    DRMUX,
    SR1MUX,
    ADDR1MUX,
    ADDR2MUX1, ADDR2MUX0,
    MARMUX,
    ALUK1, ALUK0,
    MIO_EN,
    R_W,
    DATA_SIZE,
    LSHF1,
    CONTROL_STORE_BITS
} CS_BITS;

/***************************************************************/
/* Functions to get at the control bits.                       */
/***************************************************************/
int GetIRD(int *x)           { return(x[IRD]); }
int GetCOND(int *x)          { return((x[COND1] << 1) + x[COND0]); }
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
int GetDRMUX(int *x)         { return(x[DRMUX]); }
int GetSR1MUX(int *x)        { return(x[SR1MUX]); }
int GetADDR1MUX(int *x)      { return(x[ADDR1MUX]); }
int GetADDR2MUX(int *x)      { return((x[ADDR2MUX1] << 1) + x[ADDR2MUX0]); }
int GetMARMUX(int *x)        { return(x[MARMUX]); }
int GetALUK(int *x)          { return((x[ALUK1] << 1) + x[ALUK0]); }
int GetMIO_EN(int *x)        { return(x[MIO_EN]); }
int GetR_W(int *x)           { return(x[R_W]); }
int GetDATA_SIZE(int *x)     { return(x[DATA_SIZE]); } 
int GetLSHF1(int *x)         { return(x[LSHF1]); }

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
    BEN;        /* ben register */

int READY;	/* ready bit */
  /* The ready bit is also latched as you dont want the memory system to assert it 
     at a bad point in the cycle*/

int REGS[LC_3b_REGS]; /* register file. */

int MICROINSTRUCTION[CONTROL_STORE_BITS]; /* The microintruction */

int STATE_NUMBER; /* Current State Number - Provided for debugging */ 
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

    printf("\nMemory content [0x%.4x..0x%.4x] :\n", start, stop);
    printf("-------------------------------------\n");
    for (address = (start >> 1); address <= (stop >> 1); address++)
	printf("  0x%.4x (%d) : 0x%.2x%.2x\n", address << 1, address << 1, MEMORY[address][1], MEMORY[address][0]);
    printf("\n");

    /* dump the memory contents into the dumpsim file */
    fprintf(dumpsim_file, "\nMemory content [0x%.4x..0x%.4x] :\n", start, stop);
    fprintf(dumpsim_file, "-------------------------------------\n");
    for (address = (start >> 1); address <= (stop >> 1); address++)
	fprintf(dumpsim_file, " 0x%.4x (%d) : 0x%.2x%.2x\n", address << 1, address << 1, MEMORY[address][1], MEMORY[address][0]);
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
    printf("PC           : 0x%.4x\n", CURRENT_LATCHES.PC);
    printf("IR           : 0x%.4x\n", CURRENT_LATCHES.IR);
    printf("STATE_NUMBER : 0x%.4x\n\n", CURRENT_LATCHES.STATE_NUMBER);
    printf("BUS          : 0x%.4x\n", BUS);
    printf("MDR          : 0x%.4x\n", CURRENT_LATCHES.MDR);
    printf("MAR          : 0x%.4x\n", CURRENT_LATCHES.MAR);
    printf("CCs: N = %d  Z = %d  P = %d\n", CURRENT_LATCHES.N, CURRENT_LATCHES.Z, CURRENT_LATCHES.P);
    printf("Registers:\n");
    for (k = 0; k < LC_3b_REGS; k++)
	printf("%d: 0x%.4x\n", k, CURRENT_LATCHES.REGS[k]);
    printf("\n");

    /* dump the state information into the dumpsim file */
    fprintf(dumpsim_file, "\nCurrent register/bus values :\n");
    fprintf(dumpsim_file, "-------------------------------------\n");
    fprintf(dumpsim_file, "Cycle Count  : %d\n", CYCLE_COUNT);
    fprintf(dumpsim_file, "PC           : 0x%.4x\n", CURRENT_LATCHES.PC);
    fprintf(dumpsim_file, "IR           : 0x%.4x\n", CURRENT_LATCHES.IR);
    fprintf(dumpsim_file, "STATE_NUMBER : 0x%.4x\n\n", CURRENT_LATCHES.STATE_NUMBER);
    fprintf(dumpsim_file, "BUS          : 0x%.4x\n", BUS);
    fprintf(dumpsim_file, "MDR          : 0x%.4x\n", CURRENT_LATCHES.MDR);
    fprintf(dumpsim_file, "MAR          : 0x%.4x\n", CURRENT_LATCHES.MAR);
    fprintf(dumpsim_file, "CCs: N = %d  Z = %d  P = %d\n", CURRENT_LATCHES.N, CURRENT_LATCHES.Z, CURRENT_LATCHES.P);
    fprintf(dumpsim_file, "Registers:\n");
    for (k = 0; k < LC_3b_REGS; k++)
	fprintf(dumpsim_file, "%d: 0x%.4x\n", k, CURRENT_LATCHES.REGS[k]);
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

/************************************************************/
/*                                                          */
/* Procedure : init_memory                                  */
/*                                                          */
/* Purpose   : Zero out the memory array                    */
/*                                                          */
/************************************************************/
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
void initialize(char *ucode_filename, char *program_filename, int num_prog_files) { 
    int i;
    init_control_store(ucode_filename);

    init_memory();
    for ( i = 0; i < num_prog_files; i++ ) {
	load_program(program_filename);
	while(*program_filename++ != '\0');
    }
    CURRENT_LATCHES.Z = 1;
    CURRENT_LATCHES.STATE_NUMBER = INITIAL_STATE_NUMBER;
    memcpy(CURRENT_LATCHES.MICROINSTRUCTION, CONTROL_STORE[INITIAL_STATE_NUMBER], sizeof(int)*CONTROL_STORE_BITS);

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

    initialize(argv[1], argv[2], argc - 2);

    if ( (dumpsim_file = fopen( "dumpsim", "w" )) == NULL ) {
	printf("Error: Can't open dumpsim file\n");
	exit(-1);
    }

    while (1)
	get_command(dumpsim_file);

}

/***************************************************************/
/* Do not modify the above code.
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
    //printf("Evaluating Micro_Sequencer?");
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

    int IRD = GetIRD(CURRENT_LATCHES.MICROINSTRUCTION);
    int loc_cond = GetCOND(CURRENT_LATCHES.MICROINSTRUCTION);
    int loc_cond1 = (loc_cond & 0x02) >> 1;
    int loc_cond0 = (loc_cond & 0x01);

    int next_state = 0;

    // int J[6] = {
    //     CURRENT_LATCHES.MICROINSTRUCTION[J0],
    //     CURRENT_LATCHES.MICROINSTRUCTION[J1],
    //     CURRENT_LATCHES.MICROINSTRUCTION[J2],
    //     CURRENT_LATCHES.MICROINSTRUCTION[J3],
    //     CURRENT_LATCHES.MICROINSTRUCTION[J4],
    //     CURRENT_LATCHES.MICROINSTRUCTION[J5]
    // };
    int j = GetJ(CURRENT_LATCHES.MICROINSTRUCTION);

    int BEN = CURRENT_LATCHES.BEN;
    int IR_11 = (CURRENT_LATCHES.IR & 0x0800) >> 11; //moves IR[11] into first bit
    int R = CURRENT_LATCHES.READY;

    // now, lets start using the gathered values to evaluate next state!

    branch = loc_cond1 && !loc_cond0 && BEN;
    ready = !loc_cond1 && loc_cond0 && R;
    addr_mode = loc_cond1 && loc_cond0 && IR_11;

    // J[2] = J[2] || branch;
    // J[1] = J[1] || ready;
    // J[0] = J[0] || addr_mode;
    j = j | (((branch & 0x1) << 2) | ((ready & 0x1) << 1) | (addr_mode & 0x1)); // or's j with branch'ready'addr_mode
    j &= 0x3F;

    op_bus = 0x3F & ((CURRENT_LATCHES.IR & 0xF000) >> 12); // puts opcode on op_bus

    if(IRD == 1){ // takes op-code
        next_state = op_bus;
    }
    else{ //takes J_bus
        next_state = j;
    }

    //Now I need to latch the next micro-instruction using the control_store

    //check if state is valid (for debugging)
    if(next_state > 35 || next_state==8 || next_state==10 || next_state == 11 || next_state == 34){
        printf("NEXT_STATE OUT OF BOUNDS: %d\n", next_state);
        return;
    }
    
    for(int i = 0; i<CONTROL_STORE_BITS; i++){
        NEXT_LATCHES.MICROINSTRUCTION[i] = CONTROL_STORE[next_state][i]; // next_state contains the row of the control_store, they both range from 0-37;
    }
    printf("Next State = %d\n", next_state);
    NEXT_LATCHES.STATE_NUMBER = next_state;

    // after further review, it doesn't make sense to copy into next latch, that should be done in "latch_datapath_values()"

    // //update machine state to next_latch. Assuming it works as lab2?

    // NEXT_LATCHES.PC = Low16bits(CURRENT_LATCHES.PC);
    // NEXT_LATCHES.MDR = Low16bits(CURRENT_LATCHES.MDR);
    // NEXT_LATCHES.MAR = Low16bits(CURRENT_LATCHES.MAR);
    // NEXT_LATCHES.IR = Low16bits(CURRENT_LATCHES.IR);
    // NEXT_LATCHES.N = CURRENT_LATCHES.N;
    // NEXT_LATCHES.Z = CURRENT_LATCHES.Z;
    // NEXT_LATCHES.P = CURRENT_LATCHES.P;
    // NEXT_LATCHES.BEN = CURRENT_LATCHES.BEN;
    // NEXT_LATCHES.READY = CURRENT_LATCHES.READY;
    // for(int i = 0; i < LC_3b_REGS;i++){
    //     NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
    // }

}

int memen_cycle = 0;
void cycle_memory() {
    //printf("Cycling Memory\n");
  /* 
   * This function emulates memory and the WE logic. 
   * Keep track of which cycle of MEMEN we are dealing with.  
   * If fourth, we need to latch Ready bit at the end of 
   * cycle to prepare microsequencer for the fifth cycle.  
   */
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
      
    // first I should check if I need to write. If not, I can check if a read is valid.
     if(read_write == 1){ // Write
        //Check Data_size
        if(data_size == 0){ //byte
            //Need to check if Mar[0] is 0,1
            if((CURRENT_LATCHES.MAR & 0x01) == 1){ //odd address
                // WE1, Most significant byte
                //printf("------------------------------Store: 0x%04X   IN: 0x%04X\n", CURRENT_LATCHES.MDR & 0x00FF, CURRENT_LATCHES.MAR);
                MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] = Low16bits(((CURRENT_LATCHES.MDR & 0xFF00) >> 8)); //puts the first byte of MDR into memory location

            }
            else{ //even address
                // WE0
                //printf("-----------------------------Store: 0x%04X   IN: 0x%04X\n", CURRENT_LATCHES.MDR & 0x00FF, CURRENT_LATCHES.MAR);
                MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] = Low16bits((CURRENT_LATCHES.MDR & 0x00FF));
            }
        }
        else{ // Word
            if((CURRENT_LATCHES.MAR & 0x01) == 1){ //odd address
                // bad
            }
            else{ //even address
                // WE0 and WE1, 
                MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] = Low16bits((CURRENT_LATCHES.MDR & 0x00FF));
                MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] = Low16bits((CURRENT_LATCHES.MDR & 0xFF00) >> 8);
            }
        }
     }
     else{ // Read
        if((CURRENT_LATCHES.READY == 1) && mio_en){ // Ready to Read
            //MDR = MEMORY[MAR];
            //For a byte read, mdr is loaded as usual, then logic is used to determine what byte goes into a reg
            NEXT_LATCHES.MDR = MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][0] + (MEMORY[Low16bits(CURRENT_LATCHES.MAR)>>1][1] << 8);
            NEXT_LATCHES.READY = 0;
        }
     }

}


//create variables that store the input to each gate, will use these in drive_bus();
int gate_PC_input = 0;
int gate_ALU_input = 0;
int gate_MARMUX_input = 0;
int gate_SHF_input = 0;
int gate_MDR_input = 0;

void eval_bus_drivers() {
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
      *     'A' can either be REG[IR[11:9]] if SR1MUX == 0, or REG[IR[8:6]] if SR1MUX == 1;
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
            A = CURRENT_LATCHES.REGS[reg];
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
        if(GetSR1MUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ //IR[8:6]
            int reg = ( CURRENT_LATCHES.IR & 0x01C0 ) >> 6;
            value = Low16bits(CURRENT_LATCHES.REGS[reg]);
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





}


void drive_bus() {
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

    //i believe that is all this function does.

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
            }
            else{ // word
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
        //compare current IR[11:9] to the current CC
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
            printf("--------Loading 0x%04X into Register %d\n", BUS, reg);
            NEXT_LATCHES.REGS[reg] = BUS;
            for(int i = 0; i < LC_3b_REGS; i++){
                if(i == reg) continue; // skips DR
                NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
            }
        }
        if(GetDRMUX(CURRENT_LATCHES.MICROINSTRUCTION) == 1){ // R7
            for(int i = 0; i < LC_3b_REGS; i++){
                NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
            }
            NEXT_LATCHES.REGS[7] = BUS;
            printf("--------Loading 0x%04X into Register %d\n", BUS, 7);
            printf("REGISTER 7 = 0x%04X\n", NEXT_LATCHES.REGS[7]);
        }
     }
     else{
        for(int i = 0; i < LC_3b_REGS; i++){
            NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
        }
     }
     if(load_cc){
        int bus_MSB = (BUS >> 15) & 0x01;
        if(bus_MSB == 1){
            NEXT_LATCHES.N = 1;
            NEXT_LATCHES.Z = 0;
            NEXT_LATCHES.P = 0;
        }
        else if(BUS == 0){
            NEXT_LATCHES.N = 0;
            NEXT_LATCHES.Z = 1;
            NEXT_LATCHES.P = 0;
        }
        else{
            NEXT_LATCHES.N = 0;
            NEXT_LATCHES.Z = 0;
            NEXT_LATCHES.P = 1;
        }
     }
     else{
        NEXT_LATCHES.N = CURRENT_LATCHES.N;
        NEXT_LATCHES.Z = CURRENT_LATCHES.Z;
        NEXT_LATCHES.P = CURRENT_LATCHES.P;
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
        printf("NEW PC = 0x%04X\n", NEXT_LATCHES.PC);
     }
     else{
        NEXT_LATCHES.PC = CURRENT_LATCHES.PC;
        printf("NEW PC = 0x%04X\n", NEXT_LATCHES.PC);
     }

     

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
            add2 = IR & 0x3F;
            break;
        case 2:
            add2 = IR & 0x1FF;
            break;
        case 3:
            add2 = IR & 0x7FF;
            break;
    }

    if(left_shift){
        add2 = Low16bits(add2 << 1);
    }

    printf("ADDR1MUX = %d\n", loc_ADDR1MUX);
    switch(loc_ADDR1MUX){
        case 0:
            printf("GETS HERE??\n");
            add1 = CURRENT_LATCHES.PC;
            break;
        case 1:
            if(loc_SR1MUX == 0){ //IR[11:9]
                printf("Gets Here\n");
                add1 = CURRENT_LATCHES.REGS[(IR >> 9) & 0x7];
            }
            else{
                add1 = CURRENT_LATCHES.REGS[(IR >> 6) & 0x7];
            }
            break;
    }
    printf("--------ADD1 = 0x%04X------------\n", add1);
    return Low16bits(add1 + add2);

}
