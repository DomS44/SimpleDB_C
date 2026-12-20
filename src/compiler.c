#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler.h"

MetaCommandResult do_meta_command(InputBuffer* input_buffer, Table* table){
    if(strcmp(input_buffer->buffer, ".exit") == 0){
        close_input_buffer(input_buffer);
        free_table(table);
        exit(EXIT_SUCCESS);
    }
    return META_COMMAND_UNRECOGNIZED_COMMAND;
}

PrepareResult prepare_statement(InputBuffer* input_buffer, Statement* statement){
    if(strncmp(input_buffer->buffer, "insert", 6) == 0 && (input_buffer->buffer[6] == ' ' || input_buffer->buffer[6] == '\0')){
        statement->type = STATEMENT_INSERT;

        statement->row_to_insert.id = 0;
        statement->row_to_insert.username[0] = '\0';
        statement->row_to_insert.email[0] = '\0';

        char* token = strtok(input_buffer->buffer, " ");
        short num_tokens = 0;
        while(token != NULL){
            token = strtok(NULL, " ");
            if(token != NULL){
                num_tokens++;
                switch(num_tokens){
                case 1:
                    char* end;
                    long long id = strtoll(token, &end, 10);
                    if (end == token || *end != '\0' || id < 0 || id > UINT32_MAX) {
                        return PREPARE_SYNTAX_ERROR;
                    }
                    statement->row_to_insert.id = (uint32_t)id;
                    break;
                case 2:
                    if(strlen(token) <= COLUMN_USERNAME_SIZE){
                        strcpy(statement->row_to_insert.username, token);
                    } else {
                        return PREPARE_SYNTAX_ERROR;
                    }
                    break;
                case 3:
                    if(strlen(token) <= COLUMN_EMAIL_SIZE){
                        strcpy(statement->row_to_insert.email, token);
                    } else {
                        return PREPARE_SYNTAX_ERROR;
                    }
                    break;
                default:
                    return PREPARE_SYNTAX_ERROR;
                }
            }
        }
        if(num_tokens != 3){
            return PREPARE_SYNTAX_ERROR;
        }
        return PREPARE_SUCCESS;
    }

    if(strcmp(input_buffer->buffer, "select") == 0){
        statement->type = STATEMENT_SELECT;
        return PREPARE_SUCCESS;
    }

    return PREPARE_UNRECOGNIZED_STATEMENT;
}

ExecuteResult execute_statement(Statement* statement, Table* table){
    switch(statement->type){
        case STATEMENT_INSERT:
            if(table->num_rows < TABLE_MAX_ROWS){
                serialize_row(&(statement->row_to_insert), row_slot(table, table->num_rows));
                table->num_rows++;
            } else {
                return EXECUTE_TABLE_FULL;
            }
            break;
        case STATEMENT_SELECT:
            for(uint32_t i = 0; i < table->num_rows; ++i){
                Row row;
                deserialize_row(row_slot(table, i), &row);
                print_row(&row);
            }
            break;
    }
    return EXECUTE_SUCCESS;
}
