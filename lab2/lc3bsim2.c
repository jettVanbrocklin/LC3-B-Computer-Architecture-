/*
    Remove all unnecessary lines (including this one) 
    in this comment.
    REFER TO THE SUBMISSION INSTRUCTION FOR DETAILS

    Jett Vanbrocklin 
    JWV493
*/

/***************************************************************/
/*                                                             */
/*   LC-3b Instruction Level Simulator                         */
/*                                                             */
/*   EE 460N                                                   */
/*   The University of Texas at Austin                         */
/*                                                             */
/***************************************************************/

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/***************************************************************/
/*                                                             */
/* Files: isaprogram   LC-3b machine language program file     */
/*                                                             */
/***************************************************************/

/***************************************************************/
/* These are the functions you'll have to write.               */
/***************************************************************/

void process_instruction();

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
/* Main memory.                                                */
/***************************************************************/
/* MEMORY[A][0] stores the least significant byte of word at word address A
   MEMORY[A][1] stores the most significant byte of word at word address A 
*/

#define WORDS_IN_MEM    0x08000 
int MEMORY[WORDS_IN_MEM][2];

/***************************************************************/

/***************************************************************/

/***************************************************************/
/* LC-3b State info.                                           */
/***************************************************************/
#define LC_3b_REGS 8

int RUN_BIT;	/* run bit */


typedef struct System_Latches_Struct{

  int PC,		/* program counter */
    N,		/* n condition bit */
    Z,		/* z condition bit */
    P;		/* p condition bit */
  int REGS[LC_3b_REGS]; /* register file. */
} System_Latches;

/* Data Structure for Latch */

System_Latches CURRENT_LATCHES, NEXT_LATCHES;

/***************************************************************/
/* A cycle counter.                                            */
/***************************************************************/
int INSTRUCTION_COUNT;

/***************************************************************/
/*                                                             */
/* Procedure : help                                            */
/*                                                             */
/* Purpose   : Print out a list of commands                    */
/*                                                             */
/***************************************************************/
void help() {                                                    
  printf("----------------LC-3b ISIM Help-----------------------\n");
  printf("go               -  run program to completion         \n");
  printf("run n            -  execute program for n instructions\n");
  printf("mdump low high   -  dump memory from low to high      \n");
  printf("rdump            -  dump the register & bus values    \n");
  printf("?                -  display this help menu            \n");
  printf("quit             -  exit the program                  \n\n");
}

/***************************************************************/
/*                                                             */
/* Procedure : cycle                                           */
/*                                                             */
/* Purpose   : Execute a cycle                                 */
/*                                                             */
/***************************************************************/
void cycle() {                                                

  process_instruction();
  CURRENT_LATCHES = NEXT_LATCHES;
  INSTRUCTION_COUNT++;
}

/***************************************************************/
/*                                                             */
/* Procedure : run n                                           */
/*                                                             */
/* Purpose   : Simulate the LC-3b for n cycles                 */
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
/* Purpose   : Simulate the LC-3b until HALTed                 */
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
  printf("Instruction Count : %d\n", INSTRUCTION_COUNT);
  printf("PC                : 0x%.4x\n", CURRENT_LATCHES.PC);
  printf("CCs: N = %d  Z = %d  P = %d\n", CURRENT_LATCHES.N, CURRENT_LATCHES.Z, CURRENT_LATCHES.P);
  printf("Registers:\n");
  for (k = 0; k < LC_3b_REGS; k++)
    printf("%d: 0x%.4x\n", k, CURRENT_LATCHES.REGS[k]);
  printf("\n");

  /* dump the state information into the dumpsim file */
  fprintf(dumpsim_file, "\nCurrent register/bus values :\n");
  fprintf(dumpsim_file, "-------------------------------------\n");
  fprintf(dumpsim_file, "Instruction Count : %d\n", INSTRUCTION_COUNT);
  fprintf(dumpsim_file, "PC                : 0x%.4x\n", CURRENT_LATCHES.PC);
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

/************************************************************/
/*                                                          */
/* Procedure : initialize                                   */
/*                                                          */
/* Purpose   : Load machine language program                */ 
/*             and set up initial state of the machine.     */
/*                                                          */
/************************************************************/
void initialize(char *program_filename, int num_prog_files) { 
  int i;

  init_memory();
  for ( i = 0; i < num_prog_files; i++ ) {
    load_program(program_filename);
    while(*program_filename++ != '\0');
  }
  CURRENT_LATCHES.Z = 1;  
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
  if (argc < 2) {
    printf("Error: usage: %s <program_file_1> <program_file_2> ...\n",
           argv[0]);
    exit(1);
  }

  printf("LC-3b Simulator\n\n");

  initialize(argv[1], argc - 1);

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

   MEMORY

   CURRENT_LATCHES
   NEXT_LATCHES

   You may define your own local/global variables and functions.
   You may use the functions to get at the control bits defined
   above.

   Begin your code here 	  			       */

/***************************************************************/

/***************************************************************/

int sext(int num, int bits) {
    /* Mask num to `bits` bits then sign-extend to 16 bits */
    int mask = 1 << (bits - 1);
    int trunc = num & ((1 << bits) - 1);
    return (trunc ^ mask) - mask;
}

void setcc(int num){
    /* use only low 16 bits when setting condition codes */
    int v = Low16bits(num);
    if (v & 0x8000) {
        CURRENT_LATCHES.N = 1;
        CURRENT_LATCHES.P = 0;
        CURRENT_LATCHES.Z = 0;
    } else if (v == 0) {
        CURRENT_LATCHES.Z = 1;
        CURRENT_LATCHES.N = 0;
        CURRENT_LATCHES.P = 0;
    } else {
        CURRENT_LATCHES.Z = 0;
        CURRENT_LATCHES.N = 0;
        CURRENT_LATCHES.P = 1;
    }
}


void process_instruction(){
  /*  function: process_instruction
   *  
   *    Process one instruction at a time  
   *       -Fetch one instruction
   *       -Decode 
   *       -Execute
   *       -Update NEXT_LATCHES
   */    


  int cur_instr = MEMORY[CURRENT_LATCHES.PC >> 1][0] + (MEMORY[CURRENT_LATCHES.PC>>1][1]<<8);
  // increment PC
  CURRENT_LATCHES.PC += 2;
  int opcode = ((cur_instr & 0xF000) >> 12) & 0x000F;
  int value = 0;

  if(opcode == 1){ // ADD
    int DR = (cur_instr & 0x0E00) >> 9;
    int SR1 = (cur_instr & 0x01C0) >> 6;
    if(!(cur_instr & 0x0020)){ 
      int SR2 = cur_instr & 0x0007;
      value = CURRENT_LATCHES.REGS[SR1] + CURRENT_LATCHES.REGS[SR2];
    } else { // imm5
      int imm = cur_instr & 0x001F;
      value = CURRENT_LATCHES.REGS[SR1] + sext(imm, 5);
    }
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else if(opcode == 5){ // AND
    int DR = (cur_instr & 0x0E00) >> 9;
    int SR1 = (cur_instr & 0x01C0) >> 6;
    if(!(cur_instr & 0x0020)){ //reg
      int SR2 = cur_instr & 0x0007;
      value = CURRENT_LATCHES.REGS[SR1] & CURRENT_LATCHES.REGS[SR2];
    } else { // imm5
      int imm = cur_instr & 0x001F;
      value = CURRENT_LATCHES.REGS[SR1] & sext(imm, 5);
    }
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else if(opcode == 0){ //BR
    int cc = (cur_instr & 0x0E00) >> 9;
    int n_flag = cc & 0x4;
    int z_flag = cc & 0x2;
    int p_flag = cc & 0x1;
    int offset9 = cur_instr & 0x01FF;
    int pc_offset = sext(offset9, 9) << 1; 
    if ((n_flag && CURRENT_LATCHES.N) || (z_flag && CURRENT_LATCHES.Z) || (p_flag && CURRENT_LATCHES.P)) {
        CURRENT_LATCHES.PC = Low16bits(CURRENT_LATCHES.PC + pc_offset);
    }
  }
  else if(opcode == 12){ //JMP/RET
    int BaseR = (cur_instr & 0x01C0) >> 6;
    CURRENT_LATCHES.PC = CURRENT_LATCHES.REGS[BaseR];
  }
  else if(opcode == 4){ //JSR and JSRR
    int temp_reg = CURRENT_LATCHES.PC;
    if(cur_instr & (1<<11)){ //JSR
      int offset11 = cur_instr & 0x07FF;
      CURRENT_LATCHES.PC = Low16bits(CURRENT_LATCHES.PC + (sext(offset11, 11) << 1));
    }
    else{ //JSRR
      int BaseR = (cur_instr & 0x01C0) >> 6;
      CURRENT_LATCHES.PC = CURRENT_LATCHES.REGS[BaseR];
    }
    CURRENT_LATCHES.REGS[7] = temp_reg;
  }
  else if(opcode == 2){ //LDB
    int DR = (cur_instr & 0x0E00) >> 9;
    int BaseR = (cur_instr & 0x01C0) >> 6;
    int boffset6 = cur_instr & 0x003F;
    int addr = Low16bits(CURRENT_LATCHES.REGS[BaseR] + sext(boffset6, 6));
    int byte = MEMORY[addr >> 1][addr & 0x1];
    value = sext(byte, 8);
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else if(opcode == 6){ //LDW
    int DR = (cur_instr & 0x0E00) >> 9;
    int BaseR = (cur_instr & 0x01C0) >> 6;
    int offset6 = cur_instr & 0x003F;
    int addr = Low16bits(CURRENT_LATCHES.REGS[BaseR] + (sext(offset6, 6) << 1));
    int value1 = MEMORY[addr >> 1][0];
    int value2 = MEMORY[addr >> 1][1];
    value = value1 + (value2 << 8);
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else if(opcode == 14){ //LEA
    int DR = (cur_instr & 0x0E00) >> 9;
    int offset9 = cur_instr & 0x01FF;
    value = Low16bits(CURRENT_LATCHES.PC + (sext(offset9, 9) << 1));
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
  }
  else if(opcode == 8){ //RTI
    //dont do
  }
  else if(opcode == 13){ //SHF
    int check = (cur_instr & 0x0030) >> 4;
    int DR = (cur_instr & 0x0E00) >> 9;
    int SR = (cur_instr & 0x01C0) >> 6;
    int amount = cur_instr & 0x000F;
    int src = CURRENT_LATCHES.REGS[SR] & 0xFFFF;
    if(check == 0){ //LSHF
        value = Low16bits((src << amount) & 0xFFFF);
    }
    else if(check == 1){ //RSHFL
        value = (src >> amount) & 0xFFFF;
    }
    else if (check == 3){ // RSHFA
        if (amount == 0) {
            value = src & 0xFFFF;
        } else {
            if (src & 0x8000) {
                int right = (src >> amount) & 0xFFFF;
                int mask = (0xFFFF << (16 - amount)) & 0xFFFF;
                value = Low16bits(right | mask);
            } else { 
                value = (src >> amount) & 0xFFFF;
            }
        }
    } else {
        value = src & 0xFFFF;
    }
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else if (opcode == 3){  //STB
    int SR = (cur_instr & 0x0E00) >> 9;
    int BaseR = (cur_instr & 0x01C0) >> 6;
    int boffset6 = cur_instr & 0x003F;
    int addr = Low16bits(CURRENT_LATCHES.REGS[BaseR] + sext(boffset6, 6));
    MEMORY[addr >> 1][addr & 0x1] = Low16bits(CURRENT_LATCHES.REGS[SR]) & 0x00FF;
  }
  else if(opcode == 7){ //STW
    int SR = (cur_instr & 0x0E00) >> 9;
    int BaseR = (cur_instr & 0x01C0) >> 6;
    int offset6 = cur_instr & 0x003F;
    int addr = Low16bits(CURRENT_LATCHES.REGS[BaseR] + (sext(offset6, 6) << 1));
    int val = Low16bits(CURRENT_LATCHES.REGS[SR]);
    MEMORY[addr >> 1][0] = val & 0x00FF;             
    MEMORY[addr >> 1][1] = (val >> 8) & 0x00FF;
  }
  else if(opcode == 15){  /* TRAP */
    CURRENT_LATCHES.REGS[7] = CURRENT_LATCHES.PC;
    int trap_vect = cur_instr & 0x00FF;
    int value1 = MEMORY[trap_vect][0];
    int value2 = MEMORY[trap_vect][1];
    value = value1 + (value2 << 8);
    CURRENT_LATCHES.PC = Low16bits(value);
  }
  else if(opcode == 9){ //XOR/NOT
    int DR = (cur_instr & 0x0E00) >> 9;
    int SR1 = (cur_instr & 0x01C0) >> 6;
    if(!(cur_instr & 0x0020)){ //XOR Reg
      int SR2 = cur_instr & 0x0007;
      value = CURRENT_LATCHES.REGS[SR1] ^ CURRENT_LATCHES.REGS[SR2];
    } else { 
      int imm = cur_instr & 0x1F;
      value = CURRENT_LATCHES.REGS[SR1] ^ sext(imm, 5);
    }
    CURRENT_LATCHES.REGS[DR] = Low16bits(value);
    setcc(CURRENT_LATCHES.REGS[DR]);
  }
  else{
    //Not implemented
  }

  NEXT_LATCHES.PC = CURRENT_LATCHES.PC;
  NEXT_LATCHES.N = CURRENT_LATCHES.N;
  NEXT_LATCHES.Z = CURRENT_LATCHES.Z;
  NEXT_LATCHES.P = CURRENT_LATCHES.P;
  for(int i = 0; i < LC_3b_REGS; i++){
    NEXT_LATCHES.REGS[i] = Low16bits(CURRENT_LATCHES.REGS[i]);
  }

  return;
}
