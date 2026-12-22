#include <cstdlib>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <string.h>
#include <iostream>
#include <map>
#include <string>
#include "execute.h"
#include "lexer.h"

using namespace std;
LexicalAnalyzer lexer;


std::map<std::string, int> location_table;

struct LoopCond {
    int left_operand;
    int right_operand;
    ConditionalOperatorType relop;
};

struct InstructionNode* parse_stmt_list();
struct InstructionNode* parse_stmt();
struct InstructionNode* parse_input_stmt();
struct InstructionNode* parse_output_stmt();
struct InstructionNode* parse_assign_stmt();
struct InstructionNode* parse_if_stmt();
struct InstructionNode* parse_while_stmt();
struct InstructionNode* parse_for_stmt();
struct InstructionNode* parse_switch_stmt();


int get_location(string var_name) {
    if (location_table.find(var_name) != location_table.end()) {
        return location_table[var_name];
    }
    exit(1);
}

void parse_id_list() {
    Token t = lexer.GetToken(); 
    if (t.token_type == ID) {
        location_table[t.lexeme] = next_available;
        mem[next_available] = 0;
        next_available++;
        Token next_t = lexer.peek(1);
        if (next_t.token_type == COMMA) {
            lexer.GetToken(); 
            parse_id_list();  
        }
    } else {
        exit(1);
    }
}

void parse_var_section() {
    parse_id_list();
    Token t = lexer.GetToken();
    if (t.token_type != SEMICOLON) {
        exit(1);
    }
}

int parse_primary() {
    Token t = lexer.GetToken();
    if (t.token_type == ID) {
        return get_location(t.lexeme);
    } 
    else if (t.token_type == NUM){
        int loc = next_available;
        mem[loc] = atoi(t.lexeme.c_str());
        next_available++;
        return loc;
    } 
    else {
        exit(1);
    }
}

struct LoopCond parse_condition(){
    struct LoopCond cond;
    cond.left_operand = parse_primary();
    Token relop_t = lexer.GetToken();
    if (relop_t.token_type == GREATER) cond.relop = CONDITION_GREATER;
    else if (relop_t.token_type == LESS) cond.relop = CONDITION_LESS;
    else if (relop_t.token_type == NOTEQUAL) cond.relop = CONDITION_NOTEQUAL;
    else { exit(1); }
    cond.right_operand = parse_primary();
    return cond;
}

struct InstructionNode* parse_body() {
    Token t = lexer.GetToken();
    if (t.token_type != LBRACE) {
        exit(1);
    }
    struct InstructionNode* head = parse_stmt_list();
    t = lexer.GetToken();
    if (t.token_type != RBRACE) {
        exit(1);
    }
    return head;
}

struct InstructionNode* parse_stmt_list(){
    struct InstructionNode* s1;
    struct InstructionNode* s2;
    s1 = parse_stmt();
    Token next_t = lexer.peek(1);
    if (next_t.token_type == ID || next_t.token_type == INPUT || 
        next_t.token_type == OUTPUT || next_t.token_type == IF || 
        next_t.token_type == WHILE || next_t.token_type == SWITCH || 
        next_t.token_type == FOR){
        s2 = parse_stmt_list();
        struct InstructionNode* curr = s1;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = s2;
    }
    return s1;
}

struct InstructionNode* parse_stmt(){
    Token t = lexer.peek(1);
    if (t.token_type == INPUT) {
        return parse_input_stmt();
    } else if (t.token_type == OUTPUT){
        return parse_output_stmt();
    } else if (t.token_type == ID) {    
        return parse_assign_stmt();
    } else if (t.token_type == IF) {       
        return parse_if_stmt();
    } else if (t.token_type == WHILE){    
        return parse_while_stmt();
    } else if (t.token_type == FOR) {      
        return parse_for_stmt();
    } else if (t.token_type == SWITCH) {   
        return parse_switch_stmt();
    } else {
        exit(1);
    }
}

struct InstructionNode* parse_input_stmt() {
    lexer.GetToken();
    Token id_t = lexer.GetToken();
    lexer.GetToken();
    struct InstructionNode* node = new InstructionNode;
    node->type = IN;
    node->input_inst.var_loc = get_location(id_t.lexeme);
    node->next = NULL;
    return node;
}

struct InstructionNode* parse_output_stmt() {
    lexer.GetToken();
    Token id_t = lexer.GetToken();
    lexer.GetToken();
    struct InstructionNode* node = new InstructionNode;
    node->type = OUT;
    node->output_inst.var_loc = get_location(id_t.lexeme);
    node->next = NULL;
    return node;
}

struct InstructionNode* parse_assign_stmt() {
    Token id_t = lexer.GetToken();
    int lhs = get_location(id_t.lexeme);
    Token equal_t = lexer.GetToken();
    if (equal_t.token_type != EQUAL) {
        exit(1);
    }
    int op1 = parse_primary();
    int op2 = -1; 
    ArithmeticOperatorType operation = OPERATOR_NONE;
    Token next_t = lexer.peek(1);
    if (next_t.token_type == PLUS || next_t.token_type == MINUS || 
        next_t.token_type == MULT || next_t.token_type == DIV) {
        Token op_t = lexer.GetToken(); 
        if (op_t.token_type == PLUS) operation = OPERATOR_PLUS;
        else if (op_t.token_type == MINUS) operation = OPERATOR_MINUS;
        else if (op_t.token_type == MULT) operation = OPERATOR_MULT;
        else if (op_t.token_type == DIV) operation = OPERATOR_DIV;
        op2 = parse_primary();
    }
    Token semi_t = lexer.GetToken();
    if (semi_t.token_type != SEMICOLON) {
        exit(1);
    }
    struct InstructionNode* node = new InstructionNode;
    node->type = ASSIGN;
    node->assign_inst.lhs_loc = lhs;
    node->assign_inst.op1_loc = op1;
    node->assign_inst.op2_loc = op2;
    node->assign_inst.op = operation;
    node->next = NULL;
    return node;
}

struct InstructionNode* parse_if_stmt() {
    lexer.GetToken(); 
    struct InstructionNode* node = new InstructionNode;
    node->type = CJMP; 
    struct LoopCond cond = parse_condition();
    node->cjmp_inst.condition_op = cond.relop;
    node->cjmp_inst.op1_loc = cond.left_operand;
    node->cjmp_inst.op2_loc = cond.right_operand;
    node->next = parse_body(); 
    struct InstructionNode* end_if = new InstructionNode;
    end_if->type = NOOP;
    end_if->next = NULL;
    struct InstructionNode* curr = node->next;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = end_if;
    node->cjmp_inst.target = end_if;
    return node;
}

struct InstructionNode* parse_while_stmt() {
    lexer.GetToken(); 
    struct InstructionNode* node = new InstructionNode;
    node->type = CJMP; 
    struct LoopCond cond = parse_condition();
    node->cjmp_inst.condition_op = cond.relop;
    node->cjmp_inst.op1_loc = cond.left_operand;
    node->cjmp_inst.op2_loc = cond.right_operand;
    node->next = parse_body(); 
    struct InstructionNode* loop_back = new InstructionNode;
    loop_back->type = JMP;
    loop_back->jmp_inst.target = node; 
    loop_back->next = NULL;
    struct InstructionNode* end_while = new InstructionNode;
    end_while->type = NOOP;
    end_while->next = NULL;
    struct InstructionNode* curr = node->next;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = loop_back;
    loop_back->next = end_while;
    node->cjmp_inst.target = end_while;
    return node;
}

struct InstructionNode* parse_for_stmt() {
    lexer.GetToken(); 
    lexer.GetToken(); 
    
    struct InstructionNode* step1_init = parse_assign_stmt();
    
    struct InstructionNode* step2_check = new InstructionNode;
    step2_check->type = CJMP;
    struct LoopCond cond = parse_condition();
    step2_check->cjmp_inst.condition_op = cond.relop;
    step2_check->cjmp_inst.op1_loc = cond.left_operand;
    step2_check->cjmp_inst.op2_loc = cond.right_operand;
    
    lexer.GetToken(); 
    
    struct InstructionNode* step4_update = parse_assign_stmt();
    
    lexer.GetToken(); 
    
    struct InstructionNode* step3_body = parse_body();
    
    struct InstructionNode* step5_jump = new InstructionNode;
    step5_jump->type = JMP;
    step5_jump->jmp_inst.target = step2_check; 
    step5_jump->next = NULL;
    
    struct InstructionNode* step6_exit = new InstructionNode;
    step6_exit->type = NOOP;
    step6_exit->next = NULL;
    
    step1_init->next = step2_check;
    step2_check->next = step3_body;
    
    struct InstructionNode* loop_tail = step3_body;
    while (loop_tail->next != NULL) {
        loop_tail = loop_tail->next;
    }
    loop_tail->next = step4_update;
    step4_update->next = step5_jump;
    step5_jump->next = step6_exit;
    step2_check->cjmp_inst.target = step6_exit;
    return step1_init; 
}

struct InstructionNode* parse_switch_stmt(){
    lexer.GetToken(); 
    Token target_var = lexer.GetToken(); 
    int key_loc = get_location(target_var.lexeme);
    lexer.GetToken(); 
    
    struct InstructionNode* out_of_switch = new InstructionNode;
    out_of_switch->type = NOOP;
    out_of_switch->next = NULL;
    
    struct InstructionNode* switch_start = NULL;
    struct InstructionNode* active_cjmp = NULL;
    
    while (lexer.peek(1).token_type == CASE){
        lexer.GetToken(); 
        Token val_token = lexer.GetToken(); 
        lexer.GetToken(); 
        int literal_loc = next_available;
        mem[literal_loc] = atoi(val_token.lexeme.c_str());
        next_available++;
        

        struct InstructionNode* case_check =new InstructionNode;
        case_check->type = CJMP;
        case_check->cjmp_inst.condition_op = CONDITION_NOTEQUAL;
        case_check->cjmp_inst.op1_loc = key_loc;
        case_check->cjmp_inst.op2_loc = literal_loc;
        
        struct InstructionNode* case_body = parse_body();
        
        struct InstructionNode* escape_route = new InstructionNode;
        escape_route->type = JMP;
        escape_route->jmp_inst.target = out_of_switch;
        escape_route->next = NULL;
        
        struct InstructionNode* body_tail = case_body;
        while (body_tail->next != NULL) {
            body_tail = body_tail->next;
        }
        body_tail->next = escape_route;
        
        case_check->cjmp_inst.target = case_body;
        
        if (switch_start == NULL) {
            switch_start = case_check; 
        } else {
            active_cjmp->next = case_check; 
        }
        active_cjmp = case_check;
    }
    
    if (lexer.peek(1).token_type == DEFAULT) {
        lexer.GetToken(); 
        lexer.GetToken(); 
        
        struct InstructionNode* default_code = parse_body();
        active_cjmp->next = default_code;
        
        struct InstructionNode* def_tail = default_code;
        while (def_tail->next != NULL) {
            def_tail = def_tail->next;
        }
        def_tail->next = out_of_switch;
    } else {
        active_cjmp->next = out_of_switch;
    }
    
    lexer.GetToken(); 
    return switch_start;
}

void parse_num_list() {
    Token t = lexer.GetToken();
    if (t.token_type == NUM) {
        inputs.push_back(atoi(t.lexeme.c_str())); 
        Token next_t = lexer.peek(1);
        if (next_t.token_type == NUM) {
            parse_num_list();
        }
    }
}

void parse_inputs() {
    parse_num_list();
}

struct InstructionNode* parse_Generate_Intermediate_Representation() {
    parse_var_section();
    struct InstructionNode* program_head = parse_body(); 
    parse_inputs();   
    return program_head; 
}