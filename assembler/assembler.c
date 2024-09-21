
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

#define ANSI_RESET         "\033[0m"
#define ANSI_BOLD          "\033[1m"
#define ANSI_UNDERLINE     "\033[4m"
#define ANSI_ITALIC        "\033[3m"
#define ANSI_COLOR_GREEN   "\x1B[32m"
#define ANSI_COLOR_RED     "\x1B[31m"
#define ANSI_COLOR_YELLOW  "\x1B[33m"
#define ANSI_COLOR_BLUE    "\x1B[34m"
#define ANSI_COLOR_CYAN    "\x1B[36m"
#define ANSI_COLOR_MAGENTA "\x1B[35m"
#define ANSI_COLOR_RESET   "\x1B[0m"


typedef enum opcodes_t {
	OP_NOP = 0,
	OP_LI = 1,
	OP_UI = 2,
	OP_MOV = 3,
	OP_ACC = 4,
	OP_ADD = 5,
	OP_SUB = 6,
	OP_UNUSED = 7,
	OP_SHIFT = 8,
	OP_AND = 9,
	OP_OR = 10,
	OP_JMP = 11,
	OP_STORE = 12,
	OP_LOAD = 13,
	OP_EXP = 14,
	OP_EXP_1 = 15,

	MACRO_BEGIN = 16,
	MACRO_SET = 16,
	MACRO_CALL = 16,
	MACRO_RET = 17,
	MACRO_WAIT = 18,
	// MACRO_MOVE = 17,
} opcodes_t;


typedef uint8_t byte;

typedef struct {
	const char *str;
	opcodes_t opcode;
} instruction_t;


const instruction_t instr_lookup_table[] = {
	{"NOP", OP_NOP},
	{"LI", OP_LI},
	{"UI", OP_UI},
	{"MOV", OP_MOV},
	{"ACC", OP_ACC},
	{"ADD", OP_ADD},
	{"SUB", OP_SUB},
	{"UNUSED", OP_UNUSED},
	{"SHIFT", OP_SHIFT},
	{"AND", OP_AND},
	{"OR", OP_OR},
	{"JMP", OP_JMP},
	{"STORE", OP_STORE},
	{"LOAD", OP_LOAD},
	// MACROS
	{"SET", MACRO_SET},
	{"CALL", MACRO_CALL},
	{"RET", MACRO_RET},
	{"WAIT", MACRO_WAIT},
	// {"MOVE", MACRO_MOVE},

	// ALIAS
	{"MOVE", OP_MOV},
	{"JMPIF", OP_JMP},
	{"DISP", OP_STORE},
	{"EQUAL", OP_AND},
	{"CMP", OP_AND},

	{NULL, OP_NOP},
};

const char *jump_condition_lookup[] = {
	"",
	"equal",
	"lt",
	"gt",
	"overflow",
	"input",
	"any",
	"shiftOverflow",
	"!equal",
	"!lt" ,
	"!gt" ,
	"!overflow" ,
	"!input" ,
	"!any",
	"!shiftOverflow",
};

const char *fileName;
int lineNumber;

_Noreturn void error(const char *string)
{
	printf("%s:%d: " ANSI_COLOR_RED "ERROR:" ANSI_COLOR_RESET " %s\n", fileName, lineNumber, string);
	exit(EXIT_FAILURE);
}

const instruction_t *instr_lookup(char *str)
{
	const instruction_t *instr = instr_lookup_table;
	while(instr->str != NULL)
	{
		if (strcmp(instr->str, str) == 0)
			return instr;
		instr++;
	}

	return NULL;
}

typedef struct {
	char str[16];
	int inst_num;
} label_t;

label_t labels[32];
uint16_t labelsCount;

label_t *findLabel(char *str)
{
	for (uint16_t i = 0; i < labelsCount; i++)
		if (strcmp(labels[i].str, str) == 0)
			return &labels[i];

	// add label
	strcpy(labels[labelsCount].str, str);
	if (labelsCount + 1 > sizeof(labels)/sizeof(labels[0]))
		error("out of labels!");

	return &labels[labelsCount++];
}

typedef enum {
	LABEL_LI,
	LABEL_UI,
	LABEL_2_LI,
	LABEL_2_UI,
} labelMath_t;


typedef struct {
	uint8_t opcode;
	uint8_t operand;
	uint8_t labelMath;
	label_t *label;
} IntRep_t;


IntRep_t intRep[1024];
uint16_t intRepCount;


void asmInstruction(opcodes_t opcode, int operand)
{
	IntRep_t *intRep_ptr = &intRep[intRepCount++];
	if (intRepCount >= sizeof(intRep)/sizeof(IntRep_t))
		error("Out of Instruction intermediate representation space!");

	intRep_ptr->opcode = opcode;
	intRep_ptr->operand = operand;
}

void asmInstructionLabel(opcodes_t opcode, label_t *label, labelMath_t labelMath)
{
	IntRep_t *intRep_ptr = &intRep[intRepCount];

	intRep_ptr->label = label;
	intRep_ptr->labelMath = labelMath;

	asmInstruction(opcode, 0);
}

typedef struct {
	char name[16];
	char argA[16];
	char argB[16];
} InstructionParse_t;

void asmItem(InstructionParse_t *instParse)
{
	//Labels
	if (instParse->name[strlen(instParse->name) - 1] == ':')
	{
		label_t *label = findLabel(instParse->name);
		label->inst_num = intRepCount;


		return;
	}

	const instruction_t *inst = instr_lookup(instParse->name);
	if (inst == NULL)
	{
		printf("Unkown Instruction: '%s' \n", instParse->name);
		error("Unkown Instruction");
		return;
	}

	if (inst->opcode == OP_JMP)
	{
		uint8_t jmpCondition = 0;
		for (uint8_t i = 0; i < sizeof(jump_condition_lookup)/sizeof(jump_condition_lookup[0]);i++)
			if (strcmp(jump_condition_lookup[i], instParse->argA) == 0)
				jmpCondition = i;


		asmInstruction(OP_JMP, jmpCondition);
	}
	else if (inst->opcode < MACRO_BEGIN)
	{
		uint8_t arg = 0;
		if (instParse->argA[0] == '$')
			arg = atoi(instParse->argA + 1);
		else if (isdigit(instParse->argA[0]))
			arg = atoi(instParse->argA);

		asmInstruction(inst->opcode, arg);

	}
	else if (inst->opcode == MACRO_SET)
	{
		uint16_t val = atoi(instParse->argA);
		asmInstruction(OP_LI, val & 0xF);
		asmInstruction(OP_UI, (val >> 4) & 0xF);
	}
	else if (inst->opcode == MACRO_CALL)
	{
		// uint16_t val = atoi(instParse->argA);
		uint16_t returnAddress = intRepCount + 12;
		asmInstruction(OP_LI, returnAddress & 0xF);
		asmInstruction(OP_UI, (returnAddress >> 4) & 0xF);
		asmInstruction(OP_MOV, 14);
		asmInstruction(OP_LI, (returnAddress >> 8) & 0xF);
		asmInstruction(OP_UI, (returnAddress >> 12) & 0xF);
		asmInstruction(OP_MOV, 15);
		// LABEL
		label_t *label = findLabel(instParse->argA);
		asmInstructionLabel(OP_LI, label, LABEL_LI);
		asmInstructionLabel(OP_UI, label, LABEL_UI);
		asmInstruction(OP_MOV, 1);
		asmInstructionLabel(OP_LI, label, LABEL_LI);
		asmInstructionLabel(OP_UI, label, LABEL_UI);
		asmInstruction(OP_JMP, 0);
	}
	else if (inst->opcode == MACRO_RET)
	{
		asmInstruction(OP_ACC, 15);
		asmInstruction(OP_MOV, 1);
		asmInstruction(OP_ACC, 14);
		asmInstruction(OP_JMP, 0);
	}
	else if (inst->opcode == MACRO_WAIT)
	{
		for (uint16_t i = 0; i < atoi(instParse->argA);i++)
			asmInstruction(OP_NOP, 0);
	}
	else
	{
		printf("unkown inst: %s\n", instParse->name);
		error("macros not implemented");
	}
}

void parseLine(char *line, size_t len)
{
	(void)len;
	lineNumber++;

	const char *delim = " \t\n\r";
	char *item = strtok(line, delim);
	if (item == NULL || item[0] == '#' || item[0] == ';')
		return;

	InstructionParse_t instParse;
	if (strlen(item) > sizeof(instParse.name) - 1)
		error("Label too long!");
	strncpy(instParse.name, item, sizeof(instParse.name));

	item = strtok(NULL, delim);
	if (item)
	{
		strncpy(instParse.argA, item, sizeof(instParse.argA));

		item = strtok(NULL, delim);
		if (item)
			strncpy(instParse.argB, item, sizeof(instParse.argB));
	}

	asmItem(&instParse);
}

void readInstructions(FILE *fp)
{
	ssize_t read;
	size_t len;
	char *line = NULL;

    while ((read = getline(&line, &len, fp)) != -1)
		parseLine(line, len);

	if (line)
		free(line);
}

void emitInstructions(FILE *fp)
{
	for (int instNum = 0; instNum < intRepCount; instNum++)
	{
		if (instNum % 8 == 0 && instNum > 0)
			printf("\n");
		else if (instNum % 4 == 0 && instNum > 0)
			printf(" ");
		uint8_t opcode = intRep[instNum].opcode;
		uint8_t operand = intRep[instNum].operand;

		label_t *label = intRep[instNum].label;
		if (label)
		{
			uint8_t labelMath = intRep[instNum].labelMath;
			if (labelMath == LABEL_LI)
				operand = label->inst_num & 0xF;
			else if (labelMath == LABEL_UI)
				operand = (label->inst_num >> 4) & 0xF;
			else if (labelMath == LABEL_2_LI)
				operand = (label->inst_num >> 8) & 0xF;
			else if (labelMath == LABEL_2_UI)
				operand = (label->inst_num >> 12) & 0xF;
		}

		printf("%x%x ", opcode, operand);
		uint8_t output = opcode << 4 | operand;
		fwrite(&output, 1, 1, fp);
	}
	printf("\n");
}

int main(int argc, char** argv)
{
	if (argc == 1)
		error("Requires input file");
	else if (argc == 2)
		argv[2] = "output.bin";
		// error("Requires output file");
	
	fileName = argv[1];
	char *outFileName = argv[2];


	FILE *fp = fopen(fileName, "r");
	if (fp == NULL)
		error("Unable to open input file!");
	readInstructions(fp);
	fclose(fp);


	FILE *outFp = fopen(outFileName, "w");
	if (outFp == NULL)
		error("Unable to open output file!");
	emitInstructions(outFp);
	fclose(outFp);
	
	return EXIT_SUCCESS;
}

