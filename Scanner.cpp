#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

// Token structure
struct Token {
    int srNo;
    string value;
    string category;
    int lineNo;
};

// Check if a string is a keyword
bool isKeyword(const string& word) {
    vector<string> keywords = {
        "ignite","halt","fork","bind","drop",
        "cycle","aslong","mold","yieldto",
        "signal","pick"
    };
    for(auto& k : keywords) {             // auto:string
        if(k == word) return true;
    }
    return false;
}

// Check if string is a datatype
bool isDataType(const string& word) {
    vector<string> datatypes = {"cluster","dual","blink","stone","phrase","flux"};
    for(auto& dt : datatypes) {
        if(dt == word) return true;
    }
    return false;
}

// Get specific operator category
string getOperatorCategory(const string& op) {
    if(op == "+") return "PLUS_OP";
    if(op == "-") return "MINUS_OP";
    if(op == "*") return "MULT_OP";
    if(op == "/") return "DIV_OP";
    if(op == "%") return "MOD_OP";
    if(op == "=") return "ASSIGN_OP";
    if(op == "==") return "EQ_OP";
    if(op == "!=") return "NEQ_OP";
    if(op == "<") return "LT_OP";
    if(op == ">") return "GT_OP";
    if(op == "<=") return "LTE_OP";
    if(op == ">=") return "GTE_OP";
    if(op == "&&") return "AND_OP";
    if(op == "||") return "OR_OP";
    if(op == "!") return "NOT_OP";
    if(op == "++") return "INC_OP";
    if(op == "--") return "DEC_OP";
    if(op == "+=") return "PLUS_ASSIGN_OP";
    if(op == "-=") return "MINUS_ASSIGN_OP";
    if(op == "*=") return "MULT_ASSIGN_OP";
    if(op == "/=") return "DIV_ASSIGN_OP";
    return "Operator";
}

// Check if string is an operator
bool isOperator(const string& word) {
    vector<string> operators = {
        "+", "-", "*", "/", "%", "=", "==", "!=", 
        "<", ">", "<=", ">=", "&&", "||", "!", 
        "++", "--", "+=", "-=", "*=", "/="
    };
    for(auto& op : operators) {
        if(op == word) return true;
    }
    return false;
}

// Check if character is valid for identifier continuation (letter or digit)
bool isIdentifierChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// Enhanced identifier validation
bool isValidIdentifier(const string& word) {
    // Must start with @
    if(word.empty() || word[0] != '@') return false;
    
    // Must have at least one character after @
    if(word.length() < 2) return false;
    
    // Second character must be a letter (a-z or A-Z)
    char secondChar = word[1];
    if(!((secondChar >= 'a' && secondChar <= 'z') || (secondChar >= 'A' && secondChar <= 'Z'))) {
        return false;
    }
    
    // Remaining characters must be letters or digits only
    for(size_t i = 2; i < word.length(); i++) {
        if(!isIdentifierChar(word[i])) {
            return false;
        }
    }
    
    // Extract the part after @ and check it's not a keyword
    string withoutAt = word.substr(1);
    if(isKeyword(withoutAt)) return false;
    
    return true;
}

// Check if string looks like it was meant to be an identifier but is invalid
bool looksLikeInvalidIdentifier(const string& word) {
    // Starts with @ but fails validation
    if(word.length() >= 2 && word[0] == '@') {
        return !isValidIdentifier(word);
    }
    return false;
}

// Check if string is a literal and return its specific category
string getLiteralCategory(const string& word) {
    // Boolean literals
    if(word == "true" || word == "false") return "BOOL";
    
    // Numeric literals - integer
    bool isInt = true;
    if(word.empty()) return "";
    for(size_t i = 0; i < word.length(); i++) {
        if(word[i] < '0' || word[i] > '9') {
            isInt = false;
            break;
        }
    }
    if(isInt) return "Integar";
    
    // Numeric literals - float
    bool hasDecimal = false;
    bool isFloat = true;
    for(size_t i = 0; i < word.length(); i++) {
        if(word[i] == '.') {
            if(hasDecimal) {
                isFloat = false;
                break;
            }
            hasDecimal = true;
        } else if(word[i] < '0' || word[i] > '9') {
            isFloat = false;
            break;
        }
    }
    if(isFloat && hasDecimal) return "FLOAT";
    
    return "";
}

// Check if string is a literal
bool isLiteral(const string& word) {
    return !getLiteralCategory(word).empty();
}

// Check if string is a terminator
bool isTerminator(const string& word) {
    return word == "~";
}

// Tokenize line with identifier lookahead
vector<Token> tokenizeLine(const string& line, int lineNo, int& srNo) {
    vector<Token> tokens;
    string current = "";
    bool insideQuotes = false;
    char quoteType = '\0';
    
    for(size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        
        // Handle quote characters
        if((c == '"' || c == '\'') && !insideQuotes) {
            // Process any pending word before quotes
            if(!current.empty()) {
                string category;
                if(isKeyword(current)) category = "Keyword";
                else if(isDataType(current)) category = "DataType";
                else if(isValidIdentifier(current)) category = "Identifier";
                else if(looksLikeInvalidIdentifier(current)) category = "Unknown (Invalid Identifier)";
                else if(isLiteral(current)) category = getLiteralCategory(current);
                else category = "Unknown";
                tokens.push_back({srNo++, current, category, lineNo});
                current = "";
            }
            
            // Start accumulating quoted string (including the opening quote)
            current = string(1, c);
            insideQuotes = true;
            quoteType = c;
            continue;
        }
        
        // Handle closing quote
        if(c == quoteType && insideQuotes) {
            // Complete the literal but IGNORE it
            current = "";
            insideQuotes = false;
            quoteType = '\0';
              continue;
        }
        
        // Inside quotes: accumulate all content including spaces
        if(insideQuotes) {
            current += c;
            continue;
        }
        
        // Special handling for @ - capture entire potential identifier
        if(c == '@' && current.empty()) {
            current = "@";
            
            // Look ahead and capture everything until we hit a clear delimiter
            size_t j = i + 1;
            bool foundInvalidChar = false;
            
            while(j < line.size()) {
                char nextChar = line[j];
                
                // Stop at definite delimiters
                if(nextChar == ' ' || nextChar == '(' || nextChar == ')' || 
                   nextChar == ',' || nextChar == '~' || nextChar == '{' || 
                   nextChar == '}' || nextChar == '[' || nextChar == ']' || 
                   nextChar == ';' || nextChar == '"' || nextChar == '\'') {
                    break;
                }
                
                // Stop at two-char operators
                if(j < line.size() - 1) {
                    string twoChar = string(1, nextChar) + string(1, line[j+1]);
                    if(isOperator(twoChar)) {
                        break;
                    }
                }
                
                // For single operators, check if valid identifier char
                if(nextChar == '+' || nextChar == '-' || nextChar == '*' || 
                   nextChar == '/' || nextChar == '%' || nextChar == '=' || 
                   nextChar == '<' || nextChar == '>' || nextChar == '!' || 
                   nextChar == '&' || nextChar == '|') {
                    // If we haven't accumulated any valid chars yet, this is definitely wrong
                    // If we have valid chars, this might be end of identifier
                    if(current.length() <= 1) {
                        // Just @ followed by operator - treat @ as unknown, let operator be next token
                        break;
                    } else {
                        // We have @abc- ... the operator might end the identifier or be part of error
                        // To catch @re-sult as error, we need to keep going if next is letter/digit
                        if(j < line.size() - 1 && isIdentifierChar(line[j+1])) {
                            foundInvalidChar = true;
                            current += nextChar;
                            j++;
                            continue;
                        } else {
                            // Operator truly ends this token
                            break;
                        }
                    }
                }
                
                current += nextChar;
                j++;
            }
            
            // Validate
            string category;
            if(current.length() == 1) {
                category = "Unknown";
            } else if(isValidIdentifier(current)) {
                category = "Identifier";
            } else {
                category = "Unknown (Invalid Identifier)";
            }
            
            tokens.push_back({srNo++, current, category, lineNo});
            current = "";
            i = j - 1;
            continue;
        }
        
        // Check for two-character operators
        if(i < line.size() - 1) {
            string twoChar = string(1, c) + string(1, line[i+1]);
            if(isOperator(twoChar)) {
                if(!current.empty()) {
                    string category;
                    if(isKeyword(current)) category = "Keyword";
                    else if(isDataType(current)) category = "DataType";
                    else if(isValidIdentifier(current)) category = "Identifier";
                    else if(looksLikeInvalidIdentifier(current)) category = "Unknown (Invalid Identifier)";
                    else if(isLiteral(current)) category = getLiteralCategory(current);
                    else category = "Unknown";
                    tokens.push_back({srNo++, current, category, lineNo});
                    current = "";
                }
                tokens.push_back({srNo++, twoChar, getOperatorCategory(twoChar), lineNo});
                i++;
                continue;
            }
        }
        
        // Check for single-character operators and symbols
        if(c == ' ' || c == '(' || c == ')' || c == ',' || c == '~' || 
           c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
           c == '=' || c == '<' || c == '>' || c == '!' || c == '&' || c == '|' ||
           c == '{' || c == '}' || c == '[' || c == ']' || c == ';') {
            
            if(!current.empty()) {
                string category;
                if(isKeyword(current)) category = "Keyword";
                else if(isDataType(current)) category = "DataType";
                else if(isValidIdentifier(current)) category = "Identifier";
                else if(looksLikeInvalidIdentifier(current)) category = "Unknown (Invalid Identifier)";
                else if(isLiteral(current)) category = getLiteralCategory(current);
                else category = "Unknown";

                tokens.push_back({srNo++, current, category, lineNo});
                current = "";
            }
            
            // Process the special character
            if(c != ' ') {
                string s(1, c);
                string cat;
                if(c == '~') cat = "Terminator";
                else if(c == '(' || c == ')' || c == ',' || c == '{' || c == '}' || 
                        c == '[' || c == ']' || c == ';') cat = "Symbol";
                else if(isOperator(s)) cat = getOperatorCategory(s);
                else cat = "Symbol";
                
                tokens.push_back({srNo++, s, cat, lineNo});
            }
        } else {
            current += c;
        }
    }
    
    // Process remaining word
    if(!current.empty()) {
        string category;
        if(insideQuotes) {
            category = "STRING_LITERAL";
        } else if(isKeyword(current)) {
            category = "Keyword";
        } else if(isDataType(current)) {
            category = "DataType";
        } else if(isValidIdentifier(current)) {
            category = "Identifier";
        } else if(looksLikeInvalidIdentifier(current)) {
            category = "Unknown (Invalid Identifier)";
        } else if(isLiteral(current)) {
            category = getLiteralCategory(current);
        } else {
            category = "Unknown";
        }

        tokens.push_back({srNo++, current, category, lineNo});
    }
    return tokens;
}

int main() {
    ifstream inputFile("C:\\Users\\Affan laptop\\OneDrive\\Desktop\\SCANNER\\source.txt");
    ofstream outputFile("C:\\Users\\Affan laptop\\OneDrive\\Desktop\\SCANNER\\tokens.txt");

    if(!inputFile) {
        cerr << "Error opening input file!" << endl;
        return 1;
    }

    string line;
    int lineNo = 1;
    int srNo = 1;
    vector<Token> allTokens;
    bool hasErrors = false;

    while(getline(inputFile, line)) {
        vector<Token> tokens = tokenizeLine(line, lineNo, srNo);
        allTokens.insert(allTokens.end(), tokens.begin(), tokens.end());
        lineNo++;
    }

    // Write token table to file
    outputFile << left << setw(6) << "SrNo" 
               << setw(25) << "Token" 
               << setw(30) << "Token Category" 
               << setw(10) << "Line No" << endl;
    outputFile << string(71, '=') << endl;

    for(auto& tok : allTokens) {
        outputFile << left 
                   << setw(6) << tok.srNo 
                   << setw(25) << tok.value 
                   << setw(30) << tok.category 
                   << setw(10) << tok.lineNo << endl;
        
        if(tok.category.find("Error") != string::npos) {
            hasErrors = true;
        }
    }

    if(hasErrors) {
        cout << "Lexical analysis completed with ERRORS. Check tokens.txt" << endl;
    } else {
        cout << "Lexical analysis completed successfully. Tokens written to tokens.txt" << endl;
    }

    inputFile.close();
    outputFile.close();

    return 0;
}