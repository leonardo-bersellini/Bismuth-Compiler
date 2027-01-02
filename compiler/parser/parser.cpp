#include "parser.h"

#include <memory>
#include <iostream>

#include "core/keywords.h"

Parser::Parser() 
    : recoveryHandler(errorLog, tokens, currentPos)
{}

const Token& Parser::peek(std::size_t offset) const
{
    int position = currentPos + offset;
    if(isAtEnd(position)) return tokens.back();
    return tokens.at(position);
}

Token Parser::advance() {
    if(isAtEnd()) return tokens.back();
    Token current = tokens.at(currentPos);
    currentPos++;
    return current;
}

bool Parser::isAtEnd() const {
    if(currentPos >= tokens.size()) return true;
    return (tokens.at(currentPos).type == TokenType::EndOfFile);
}

bool Parser::isAtEnd(int pos) const {
    if(pos >= tokens.size()) return true;
    return (tokens.at(pos).type == TokenType::EndOfFile);
}

/*
 * Restituisce true se il tokentype assegnato ad essa corrisponde al token attuale della lista.
 */

bool Parser::check(TokenType type) const {
    return (tokens.at(currentPos).type == type);
}

/*
 * Restutuisce true se il tokentype assegnato ad essa corrisponde al token futuro nella lista.
 * In caso contrario, restituisce false ed aggiunge un log di errore.
 * 
 * Se specificato (flag bool), esegue un recovery di default, ovvero ghost recovery, per i
 * casi più probabili.
 */

bool Parser::expect(TokenType type, bool applyGhostRecovery) 
{
    if(peek().type == type) {
        advance(); //consuma il token atteso
        return true;
    }

    Token t;
    t.type = type;
    errorLog->addError("expected " + typeToString(t.type) + " before " + typeToString(peek().type), peek().position);

    //recovery di default
    if(applyGhostRecovery) {
        recoveryHandler.ghostToken(type);
    }

    return false;
}

/*
 * Queste due funzioni si occupano di fornire un metodo di creazione automatico di un
 * nodo AST, inizializzandolo in automatico con dati di base non di competenza del blocco che
 * richiama la funzione stessa; per esempio la posizione.
 */
template<typename T>
    requires std::derived_from<T, Stmt>
std::unique_ptr<T> Parser::make_unique_stmt()
{
    std::unique_ptr<T> s = std::make_unique<T>();
    s->position = tokens.at(currentPos).position;

    return s;
}

template<typename T>
    requires std::derived_from<T, Expr>
std::unique_ptr<T> Parser::make_unique_expr()
{
    std::unique_ptr<T> e = std::make_unique<T>();
    e->position = tokens.at(currentPos).position;

    return e;
}

/*
 * Punto di ingresso per il parsing del programma.
 * si occupa di elaborare e conservare gli statements corrispondenti ai token in un oggetto *<program>
 */

std::unique_ptr<Program> Parser::parseProgram(const std::vector<Token>& tokens, ErrorLog &errorLog)
{
    this->tokens = tokens;
    this->errorLog = &errorLog;
    currentPos = 0;

    std::unique_ptr<Program> program = std::make_unique<Program>(); //contenitore del programma parsato

    while(!isAtEnd())
    {
        program->statements.push_back(parseStatement());
    }

    return program;
}

/*
 * Funzione di parsing di ogni statement. [entry point del parsing stmt]
 * Rispecchiando la grammatica del linguaggio, interpreta le sequenze di token in modo da
 * formare degli statements, controllando la presenza di terminatori e caratteri di grammatica.
 * In sintesi si occupa di riconoscere quale tipo di stmt corrisponde ai token presenti, 
 * in modo da instradare la creazione del corretto tipo di oggetto_stmt.
 */

std::unique_ptr<Stmt> Parser::parseStatement()
{
    if(check(TokenType::LBrace))
    {
        // Nuovo Scope
        return parseScopeStmt();
    }
    else if(check(TokenType::TypeKeyword) || check(TokenType::VoidKeyword))
    {
        //Dichiarazione (anche Array) o Funzione

        int peek_size = 2;

        if(peek(1).type == TokenType::Star) peek_size++;

        if(peek(1).type == TokenType::LBracket) {
            //si aggiungono un numberIdentifier + RBracket, e il function-identifier
            peek_size += 3;
        }

        if(peek(peek_size).type == TokenType::LParen)
            return parseFunctionStmt();
        else
            return parseDeclarationStmt();
    }
    else if(check(TokenType::Identifier) && peek(1).type == TokenType::Identifier)
    {
        // identifier identifier(   := funzione che ritorna una struct
        if(peek(2).type == TokenType::LParen)
            return parseFunctionStmt();

        // supposizione temporanea: due identifier sono una dichiarazione "<struct> name";
        return parseDeclarationStmt();
    }
    else if(check(TokenType::ConstKeyword)) 
    {
        //Dichiarazione const

        if(peek(1).type == TokenType::TypeKeyword || peek(1).type == TokenType::Identifier) {
            return parseDeclarationStmt(true);
        } else {
            errorLog->addError("expected declaration after const keyword", peek().position);
            advance(); //consuma const
        }
    }
    else if(check(TokenType::ReturnKeyword))
    {
        // Return stmt

        return parseReturnStmt();
    }
    else if(check(TokenType::IfKeyword))
    {
        // If Statement

        return parseIfStmt();
    }
    else if(check(TokenType::WhileKeyword))
    {
        // While Statement

        return parseWhileStmt();
    }
    else if(check(TokenType::ForKeyword))
    {
        // For Statement

        return parseForStmt();
    }
    else if(check(TokenType::NamespaceKeyword))
    {
        // Namespace Declaration
        return parseNamespaceStmt();
    }
    else if(check(TokenType::SwitchKeyword))
    {
        return parseSwitchStmt();
    }
    else if(check(TokenType::BreakKeyword))
    {
        // Break Instruction

        advance();                       // consuma 'break'
        expect(TokenType::Semicolon, true);    // consuma ';'
        return make_unique_stmt<BreakStmt>();
    }
    else if(check(TokenType::ContinueKeyword))
    {
        // Continue Instruction

        advance();                       // consuma 'continue'
        expect(TokenType::Semicolon, true);    // consuma ';'
        return make_unique_stmt<ContinueStmt>();

    } 
    else if(check(TokenType::OutputKeyword)) 
    {
        return parseOutputStmt();
    } 
    else if(check(TokenType::InputKeyword))
    {
        return parseInputStmt();
    }
    else if(check(TokenType::StructKeyword))
    {
        return parseStructStmt();
    }
    else {
        // Espressione
        auto expr = parseExpr();
        expect(TokenType::Semicolon);

        //ritorna uno stmt di espressione
        auto stmt = make_unique_stmt<ExpressionStmt>();
        stmt->expr = std::move(expr);
        return stmt;
    }

    return make_unique_stmt<ErrorStmt>();
}

/**
 * FUNZIONI DI PARSING <STMT>
 * Queste funzioni sottostanti hanno il compito di racchiudere la logica di gestione e creazione
 * di oggetti stmt, in modo da mantenere la struttura di dispatch generale (parseStmt) più pulita,
 * ed anche in modo da rendere ogni logica di parsing richiamabile da più punti.
 */

/*
 * Funzione di parsing dei blocchi scope {...}.
 * Questa funzione si occupa del parsing di un nuovo scope, che ritorna uno stmt di tipo Block,
 * contenente una serie di altri stmt, ovvero le istruzioni da eseguire in quello scope.
 * In caso di errore, ritorna un errorStmt.
 */

std::unique_ptr<Stmt> Parser::parseScopeStmt()
{
    expect(TokenType::LBrace, true); // verifica '{'

    auto scope = make_unique_stmt<BlockStmt>();

    while(!isAtEnd() && peek().type != TokenType::RBrace)
    {
        scope->statements.push_back(parseStatement()); //ogni scope contiene un elenco di stmt
    }

    if(isAtEnd()) {
        errorLog->addError("Expected '}' before end of file", peek().position);
    } else {
        bool closed = expect(TokenType::RBrace);

        if(!closed) {
            auto s = make_unique_stmt<ErrorStmt>();
            return s;
        }
    }

    return scope;
}

/*
 * Questa funzione ritorna il parsing di uno scope, permettendo però come opzione valida
 * anche una sola istruzione senza {} branches per delimitare lo scope.
 * Questa struttura permette di scrivere singoli stmt al posto di uno scope
 * come istruzioni per delle keyword (if, for...).
 */

std::unique_ptr<Stmt> Parser::parseBranchBody()
{
    std::unique_ptr<Stmt> body;

    if(check(TokenType::LBrace))
        body = parseScopeStmt();
    else
        body = parseStatement();

    return body;
}

/*
 * Questa funzione helper permette di ricostruire il tipo di una variabile
 * dichiarata, partendo dal primo token del typename.
 * Risulta necessaria per centralizzare il parsing di dichiarazioni di tipi 
 * complessi, come per le strutture.
 */

Type Parser::parseDeclarationType(bool isConst)
{
    auto parsePointerType = [&]() -> Type 
    {
        PrimitiveType base = types::toPrimitiveType(advance().lexeme);
        int depth = 0;
        while(check(TokenType::Star)) {
            advance(); depth++;
        }
        return PointerType(base, depth, isConst);
    };

    if(check(TokenType::TypeKeyword) || check(TokenType::VoidKeyword)) 
    {
        // array o tipo primitivo

        if(peek(1).type == TokenType::LBracket) 
            return parseArrayType(isConst);

        if(peek(1).type == TokenType::Star)
            return parsePointerType();

        return Type{types::toPrimitiveType(advance().lexeme)};
    }

    if(check(TokenType::Identifier))
    {
        return Type{StructType(advance().lexeme)};
    }

    errorLog->addError("expected a type", peek().position);
    return Type{PrimitiveType::Error};
}

/*
 *  Questa espressione deduce e ricostruisce il tipo di un array,
 *  analizzando i token correnti e segnalando eventuali errori.
 */

Type Parser::parseArrayType(bool isConst)
{
    PrimitiveType elementType = types::toPrimitiveType(advance().lexeme); //type keyword

    expect(TokenType::LBracket, true);

    // conversione di int[] a puntatore
    if(check(TokenType::RBracket)) {
        advance();
        return PointerType(elementType, 1, isConst); 
    }

    auto size_expr = parseExpr();

    if(peek(1).type == TokenType::Star) {
        errorLog->addError("could not declare a pointer to an array", peek(1).position);
        return Type(PrimitiveType::Error);
    }

    expect(TokenType::RBracket, true);

    auto parseNumberSizeExpr = [&](const NumberExpr* d)
    {
        if(!d->isInteger) {
            errorLog->addError("size identifier in array must be integer", peek().position);
            recoveryHandler.synchronize({TokenType::Semicolon});
            return Type(PrimitiveType::Error);
        }

        ArrayType arr(elementType, static_cast<std::size_t>(d->value));
        return Type{arr};
    };

    if(auto d = dynamic_cast<const NumberExpr*>(size_expr.get())) 
        return parseNumberSizeExpr(d);
    
    if(auto d = dynamic_cast<const UnaryExpr*>(size_expr.get())) 
    {
        if(d->op == TokenType::Minus) {
            errorLog->addError("size identifier cannot be negative", peek().position);
            return Type(PrimitiveType::Error);
        }

        if(d->op == TokenType::Plus) 
        {
            if(auto n = dynamic_cast<const NumberExpr*>(d->operand.get()))
                return parseNumberSizeExpr(n);

            errorLog->addError("size identifier in array must be a number", peek().position);
            return Type(PrimitiveType::Error);
        }
    }    

    errorLog->addError("expected a numeric expression as array size identifier", peek().position);
    recoveryHandler.synchronize({TokenType::Semicolon});
    return Type(PrimitiveType::Error);
}

/*
 * Questa funzione permette di centralizzare la logica di controllo ed esecuzione del parsing
 * di un nome qualificato (a::b). 
 * Ritorna sia un pair con una string singola (il name) e la struttura utilizzata per rappresentare
 * un insieme di qualifiers.
 * Inizia la procedura di parsing da un identifier.
 */

QualifiedName Parser::resolveQualifiedName()
{
    Token identifierTkn = advance();

    if(identifierTkn.type != TokenType::Identifier) {
        errorLog->addError("expected an identifier as valid name, received none", peek().position);
        recoveryHandler.synchronize({TokenType::LBrace, TokenType::RBrace});
        QualifiedName p;
        return p;
    }

    QualifiedName result;
    result.qualifiers.push_back(identifierTkn.lexeme);

    while(check(TokenType::ColonColon))
    {
        advance(); //consuma ::

        if(!check(TokenType::Identifier)) {
            errorLog->addError("expected identifier after '::' in qualified name", peek().position);
            break;
        }

        result.qualifiers.push_back(advance().lexeme);
    }

    //l'ultimo identifier è il name
    result.name = std::move(result.qualifiers.back());
    result.qualifiers.pop_back();

    return result;
}

/*
 * Funzione di parsing degli stmt di dichiarazione.
 * Le dichiarazioni si dividono in "pure" e "con inizializzazione".
 * ovvero int x; e int x = 5;
 */

std::unique_ptr<Stmt> Parser::parseDeclarationStmt(bool isConstDeclaration)
{
    if(isConstDeclaration) advance(); //consuma 'const'

    //costruzione del tipo
    Type type = parseDeclarationType(isConstDeclaration);

    if(type.isError() || type.is(PrimitiveType::Void)) 
    {
        if(type.is(PrimitiveType::Void))
            errorLog->addError("could not declare a variable of type void", peek().position);

        recoveryHandler.synchronize({TokenType::Semicolon, TokenType::RParen});
        return make_unique_stmt<ErrorStmt>();
    }

    //creazione dello stmt
    auto d = make_unique_stmt<DeclarationStmt>();
    d->type = std::move(type);
    d->isConst = isConstDeclaration;
    d->initializer = nullptr;

    // lettura del nome (identifier)
    std::string name = peek().lexeme;             // legge il nome presumendo che sia un identifier
    d->name = std::move(name);

    bool isValid = expect(TokenType::Identifier); // verifica identifier e lo consuma

    if(!isValid) {
        recoveryHandler.synchronize({TokenType::Semicolon, TokenType::RParen});
        return make_unique_stmt<ErrorStmt>();
    }

    if(check(TokenType::Equal)) 
    {
        // Dichiarazione con inizializzazione
        advance();      //consuma '='
        d->initializer = std::move(parseExpr());
    }

    // errore intelligente (typo)
    if(check(TokenType::EqualEqual)) {
        errorLog->addWarning("did you mean to write '=' instead of '=='?", peek().position);
    }

    // errore intelligente per array (diversi dal c++)
    if(check(TokenType::LBracket) && peek(1).type == TokenType::IntegerLiteral) 
    {
        std::string correctForm = types::toString(type) + "[" + peek(1).lexeme + "] " + d->name;
        errorLog->addWarning("if you are trying to declare an array, you should use the form: "+ correctForm, peek().position);
    }
    
    expect(TokenType::Semicolon, true);

    return d;
}

/*
 * Funzione di parsing degli stmt di tipo function.
 * Questi stmt corrispondono alle dichiarazioni di una funzione,
 * che accetta returntype, arguments e uno scope come body.
 */

std::unique_ptr<Stmt> Parser::parseFunctionStmt()
{
    //costruzione del tipo di ritorno
    Type returnType = parseDeclarationType();

    auto function = make_unique_stmt<FunctionStmt>();

    std::string identifier = peek().lexeme; // consuma nome funzione
    bool valid = expect(TokenType::Identifier);

    if(returnType.isError()) errorLog->addError("error: returning <errortype> in function: " + identifier, peek().position);
    if(!valid) {
        recoveryHandler.synchronize({TokenType::TypeKeyword});
        return make_unique_stmt<ErrorStmt>();
    }

    expect(TokenType::LParen, true);

    // --- parametri --- //
    std::vector<FunctionParam> params;

    auto atListEnd = [&] {
        return check(TokenType::RParen) || check(TokenType::LBrace)
            || check(TokenType::Semicolon) || isAtEnd();
    };

    while(!atListEnd())
    {
        bool isConst = false;
        if(check(TokenType::ConstKeyword)) {
            advance();
            isConst = true;
        }

        Type paramType = parseDeclarationType(isConst);

        if(paramType.is(PrimitiveType::Void)) {
            errorLog->addError("function parameter cannot be of type void", peek().position);
        }

        if(!check(TokenType::Identifier)) 
        {
            errorLog->addError("expected a parameter name in function '" + identifier + "'", peek().position);
            // ciclo di sync (la recovery consumerebbe anche l'ultimo token)
            while(!isAtEnd() && !check(TokenType::RParen) && !check(TokenType::Comma) &&
                !check(TokenType::Semicolon) && !check(TokenType::LBrace)) advance();
        } 
        else {
            std::string paramName = advance().lexeme;  // legge il nome del parametro
            params.push_back(FunctionParam(paramType, paramName, isConst));
        }

        if(!check(TokenType::RParen)) expect(TokenType::Comma, true);
    }

    expect(TokenType::RParen, true);

    auto body = parseScopeStmt();

    function->name = identifier;
    function->returnType = returnType;
    function->params = std::move(params);
    function->body = std::move(body);
    return function;

}

/*
 * Funzione di parsing degli stmt di return
 */

std::unique_ptr<Stmt> Parser::parseReturnStmt()
{
    advance(); //consuma 'return'

    auto r = make_unique_stmt<ReturnStmt>();

    if(check(TokenType::Semicolon)) {
        //return senza valore
        r->value = nullptr;
        advance();
    } else {
        r->value = parseExpr();
        expect(TokenType::Semicolon, true); //consuma ;
    }

    return r;
}

/*
 * Funzione di parsing degli stmt di tipo if.
 * Controlla anche la struttura elif/else, che annida un if dentro l'altro.
 */

std::unique_ptr<Stmt> Parser::parseIfStmt()
{
    auto ifStmt = make_unique_stmt<IfStmt>();

    advance();                      //consuma 'if' oppure 'elif'
    expect(TokenType::LParen, true);
    auto condition = parseExpr();   // Lettura della condizione tra parentesi
    expect(TokenType::RParen, true);

    // if body
    std::unique_ptr<Stmt> body = parseBranchBody();

    // --- elif --- //
    std::unique_ptr<Stmt> elseBranch = nullptr;

    if(check(TokenType::ElifKeyword)) {
        elseBranch = parseIfStmt(); //ricorsione e annidamento nuovo if
    }

    // --- else --- //
    else if(check(TokenType::ElseKeyword)) {
        advance(); //consuma 'else'

        elseBranch = parseBranchBody();
    }

    // --- nodo if --- //
    ifStmt->condition = std::move(condition);
    ifStmt->thenBranch = std::move(body);
    ifStmt->elseBranch = std::move(elseBranch);
    return ifStmt;
}

/*
 * Funzione di parsing degli stmt di tipo for.
 * esegue il controllo delle condizioni (init, cond, update) facoltative e crea un forstmt.
 *
 * Schema concettuale:
 * 'for' '(' init? ';' condition? ';' update? ')' body
 *
 * ognuno di questi elementi può essere assente (membri di forStmt nullptr).
 */

std::unique_ptr<Stmt> Parser::parseForStmt()
{
    auto forStmt = make_unique_stmt<ForStmt>();

    advance(); //consuma 'for'
    expect(TokenType::LParen, true);

    // --- controllo init --- //

    if(check(TokenType::Semicolon)) {
        advance(); //consuma ';'
    } else {
        auto init = parseStatement();
        forStmt->init = std::move(init);
    }

    // --- controllo condition --- //

    if(check(TokenType::Semicolon)) {
        advance();
    } else {
        auto cond = parseExpr();
        forStmt->condition = std::move(cond);

        expect(TokenType::Semicolon, true);
    }

    // --- controllo update --- //
    if(check(TokenType::RParen)) {
        advance();
    } else {
        auto update = parseExpr();
        forStmt->update = std::move(update);

        expect(TokenType::RParen, true);
    }

    auto body = parseBranchBody();
    forStmt->body = std::move(body);

    return forStmt;
}

/*
 * Questa funzione si occupa del parsing degli stmt dei cicli while.
 */

std::unique_ptr<Stmt> Parser::parseWhileStmt()
{
    auto wStmt = make_unique_stmt<WhileStmt>();

    advance(); //consuma 'while'

    expect(TokenType::LParen, true);
    auto cond = parseExpr();
    expect(TokenType::RParen, true);

    auto body = parseBranchBody();

    wStmt->condition = std::move(cond);
    wStmt->body = std::move(body);

    return wStmt;
}

/*
 * Questa funzione si occupa del parsing degli switch stmt
 */

std::unique_ptr<Stmt> Parser::parseSwitchStmt()
{
    auto _switch = make_unique_stmt<SwitchStmt>();
    advance(); //consuma switch

    expect(TokenType::LParen, true);
    auto cond = parseExpr();
    expect(TokenType::RParen, true);

    _switch->scrutinee = std::move(cond);

    bool foundDefault = false;

    expect(TokenType::LBrace, true);
    while(!isAtEnd() && peek().type != TokenType::RBrace) 
    {
        if(check(TokenType::CaseKeyword)) 
        {
            auto _case = std::move(parseCaseStmt()); 
            _switch->cases.push_back(std::move(_case));
        }
        else if(check(TokenType::DefaultKeyword)) 
        {
            if(!foundDefault) {
                _switch->_default = std::move(parseDefaultStmt());
                foundDefault = true;
            } else {
                errorLog->addError("invalid second default in switch", peek().position);
                recoveryHandler.synchronize({TokenType::CaseKeyword, TokenType::RBrace});
            }
        }
        else {
            errorLog->addError("invalid word in stmt body: " + typeToString(peek().type), peek().position);
            return make_unique_stmt<ErrorStmt>();
        }
    }

    if(isAtEnd()) {
        errorLog->addError("Expected '}' before end of file", peek().position);
    } else {
        bool closed = expect(TokenType::RBrace, true);

        if(!closed) {
            auto s = make_unique_stmt<ErrorStmt>();
            return s;
        }
    }

    return _switch;
}

/*
 * Questa funzione si occupa del parsing dei case stmt.
 * Viene richiamata solo all'interno del parsing di un istruzione switch,
 * genera una serie di case annidati (case che puntano ad altri case) nel caso di case
 * senza body (dove si generano più case con lo stesso body).
 */

std::unique_ptr<CaseStmt> Parser::parseCaseStmt() 
{
    advance(); //consuma case

    auto _case = make_unique_stmt<CaseStmt>();
    _case->label = std::move(parseExpr());
            
    expect(TokenType::Colon, true);

    while(!isAtEnd() && peek().type != TokenType::CaseKeyword && peek().type != TokenType::RBrace 
        && peek().type != TokenType::DefaultKeyword)
    {
        _case->body.push_back(std::move(parseStatement()));
    }

    if(isAtEnd()) {
        errorLog->addError("Expected case, default stmt or close brace before end of file", peek().position);
    }

    if(check(TokenType::CaseKeyword)) {
        if(_case->body.size() == 0) {
            _case->body.push_back(std::move(parseCaseStmt()));
        }
    }

    return _case;
}

/*
 * Questa funzione di occupa del parsing dei default stmt. Questo parsing viene richiamato
 * solo all'interno dell'elaborazione di uno switch stmt 
 */

std::unique_ptr<DefaultStmt> Parser::parseDefaultStmt()
{
    auto _default = make_unique_stmt<DefaultStmt>();

    advance(); //consuma default
    expect(TokenType::Colon, true);

    while(!isAtEnd() && peek().type != TokenType::RBrace && peek().type != TokenType::CaseKeyword) {
        auto st = parseStatement();

        _default->body.push_back(std::move(st));
    }

    if(isAtEnd()) {
        errorLog->addError("expected '}' to close switch stmt before end of file", peek().position);
    }

    if(check(TokenType::CaseKeyword)) {
        errorLog->addError("invalid case stmt in default", peek().position);
    }

    return _default;
}

/*
 * Questa funzione si occupa del parsing delle dichiarazioni di namespace
 */

std::unique_ptr<Stmt> Parser::parseNamespaceStmt()
{
    advance(); //consuma namespace

    auto _namespace = make_unique_stmt<NamespaceStmt>();
    
    if(!check(TokenType::Identifier)) {
        errorLog->addError("expected identifier after namespace declaration keyword", peek().position);
        return make_unique_stmt<ErrorStmt>();
    }    
    _namespace->name = advance().lexeme;
    
    expect(TokenType::LBrace, true);
    while(!isAtEnd() && peek().type != TokenType::RBrace) {
        _namespace->body.push_back(std::move(parseStatement()));
    }

    if(isAtEnd()) {
        errorLog->addError("Expected '}' before end of file", peek().position);
    }
    expect(TokenType::RBrace, true);

    return _namespace;
}

/*
 * Questa funzione si occupa del parsing degli stmt di call della funzione
 * built-in di print.
 * Permette la concatenazione di più espressioni tramite operator<<. 
 * Accetta anche assenza di espressioni da stampare (a livello semantico).
 */

std::unique_ptr<Stmt> Parser::parseOutputStmt()
{
    auto out = make_unique_stmt<OutputStmt>();
    advance(); //consuma keyword

    while(check(TokenType::LessLess)) 
    {
        advance();
        out->contents.push_back(std::move(parseExpr()));
    }
    expect(TokenType::Semicolon, true);

    return out;
}

/*
 * Questa funzione si occupa del parsing degli stmt di tipo "get-input".
 * Ovvero le chiamate built-in alle funzioni runtime di read della console.
 * Funziona allo stesso modo dello stmt di output, con concatenazione tramite >>.
 */

std::unique_ptr<Stmt> Parser::parseInputStmt()
{
    auto read = make_unique_stmt<InputStmt>();
    advance(); //consuma keyword

    while(check(TokenType::GreaterGreater)) 
    {
        advance();
        read->targets.push_back(std::move(parseExpr()));
    }
    expect(TokenType::Semicolon, true);

    return read;
}

/*
 * Esegue il parsing della dichiarazione di una struttura.
 * Questa dichiarazione corrisponde alla creazione di un prototipo.
 */

std::unique_ptr<Stmt> Parser::parseStructStmt()
{
    std::unique_ptr<StructStmt> structstmt = make_unique_stmt<StructStmt>();

    advance(); //consuma keyword
    
    std::string name = peek().lexeme;
    structstmt->name = std::move(name);

    bool valid = expect(TokenType::Identifier);

    if(!valid) {
        recoveryHandler.synchronize({TokenType::Semicolon, TokenType::RBrace});
        return make_unique_stmt<ErrorStmt>();
    }

    expect(TokenType::LBrace, true);
    
    while(!check(TokenType::RBrace) && !isAtEnd()) {
        structstmt->members.push_back(std::move(parseStatement()));
    }
    
    if(isAtEnd()) {
        errorLog->addError("expected '}' in struct definition before end of file", peek().position);
        return make_unique_stmt<ErrorStmt>();
    }
    expect(TokenType::RBrace);
    expect(TokenType::Semicolon, true);

    return structstmt;
}

/**
 * FUNZIONI DI PARSING <EXPR>
 * Questa funzioni sono chiamate in ordine di precedenza a seguito di parseStmt, tramite il
 * punto di ingresso parseExpr(), che ha il compito di instradare correttamente il parsing partendo
 * dal livello più esterno della catena.
 * In base all'ordine di precedenza degli operatori, si controlla in ogni funzione se è presente
 * l'operatore a cui essa è dedicata. Le prime funzioni ad essere chiamate sono, per struttura, quelle
 * corrispondenti agli operatori con precedenza più bassa. La precedenza è indicata dall'ordine di
 * scrittura delle funzioni, le prime nel documento da questo puntoc corrispondono alla precedenza più
 * bassa, come già detto.
 * La precedenza è garantita dalla struttura delle espressioni che, prima di controllare se il 'loro'
 * operatore/i è presente, richiamano la funzione al livello sottostante. questo garantisce che le
 * funzioni più in basso nella catena siano eseguite per prime.
 * END
 *
 * nota: se si desidera modificare la funzione a top-level della catena (corrispondente alla più
 * bassa precedenza), allora sarà necessario sostituire la chiamate nell'entry-point parseExpr() con
 * la chiamata alla nuova funzione che si desidera aggiungere in cima alla catena.
 **/

/*
 * Punto di ingresso della catena di parsing degli oggetti <Expr>.
 * Ha il compito di richiamare la prima funzione della catena, fungendo da
 * entry point modificabile.
 * Richiama la prima funzione della catena di parsing<Expr>.
 */

std::unique_ptr<Expr> Parser::parseExpr()
{
    return parseAssignment();
}

/*
 * Si occupa del parsing di un assegnazione, con la precedenza più bassa.
 * L'assegnazione è un espressione right-associative, ovvero associa operazioni da
 * destra a sinistra.
 */

std::unique_ptr<Expr> Parser::parseAssignment()
{
    auto target = parseLogicalOr();

    // lambda utilizzata per raccogliere la logica di parseAssign base
    auto parseAssign = [&]() -> std::unique_ptr<Expr> 
    {
        if(!target->isLValue()) {
            errorLog->addError("could not resolve an assignment on an expression which is not an lvalue", peek().position);
            recoveryHandler.synchronize({TokenType::Semicolon});
            return make_unique_expr<ErrorExpr>();
        }

        advance(); //consuma '=' (o tkn corrente)
        auto value = parseAssignment(); //right-associative

        // ricostruzione del nome letterale del target
        std::string name;
        if(auto varExpr = dynamic_cast<const VariableExpr*>(target.get())) {
            name = varExpr->name;
        }
        else if(auto obj = dynamic_cast<const ObjectAccessExpr*>(target.get())) {
            name = obj->member;
        }
        else if(auto un = dynamic_cast<const UnaryExpr*>(target.get())) {
            if(un->op == TokenType::Star) {//ptr deref (*p)
                if(auto var = dynamic_cast<const VariableExpr*>(un->operand.get()))
                    name = var->name;
            }
        }
        else if(auto arr = dynamic_cast<const ArrayAccessExpr*>(target.get())) {
            if(auto v = dynamic_cast<const VariableExpr*>(arr->base.get())) {
                name = v->name;
            }
        }

        auto assign = make_unique_expr<AssignmentExpr>();
        assign->target_name = std::move(name);
        assign->target = std::move(target);
        assign->value = std::move(value);
        return assign;
    };

    if(check(TokenType::Equal))
    {
        return parseAssign();
    }
    // assegnazioni composte con operatori [+=, -=, *=, /=]
    else if(check(TokenType::PlusEqual) || check(TokenType::MinusEqual)
            || check(TokenType::StarEqual) || check(TokenType::SlashEqual)) 
    {
        TokenType op;
        if(check(TokenType::PlusEqual)) op = TokenType::Plus;
        else if(check(TokenType::MinusEqual)) op = TokenType::Minus;
        else if(check(TokenType::StarEqual))  op = TokenType::Star;
        else if(check(TokenType::SlashEqual)) op = TokenType::Slash;

        auto assign_ = parseAssign();

        if(dynamic_cast<const ErrorExpr*>(assign_.get())) 
            return assign_;

        // l'assegnazione non ha dato errore, quindi è di tipo AssignExpr
        AssignmentExpr* assign_ptr = static_cast<AssignmentExpr*>(assign_.release());
        std::unique_ptr<AssignmentExpr> assign(assign_ptr);

        auto composed_assign = make_unique_expr<OpComposedAssignmentExpr>();
        composed_assign->assignment = std::move(assign);
        composed_assign->op = std::move(op);
        return composed_assign;
    }

    return target;
}

/*
 * Punto di ingresso delle funzioni di parsing per operatori logici.
 * Questa funzione si occupa di effettuare il parsing dell'operatore OR [!] (se presente),
 * in caso contrario, si scende ai prossimi livelli di controllo logico.
 */

std::unique_ptr<Expr> Parser::parseLogicalOr()
{
    auto left = parseLogicalAnd();
    
    while(check(TokenType::LogicalOr)) {
        TokenType op = advance().type;
        auto right = parseLogicalAnd();

        auto binExpr = make_unique_expr<BinaryExpr>();
        binExpr->op = op;
        binExpr->left = std::move(left);
        binExpr->right = std::move(right);
        left = std::move(binExpr);
    }

    return left;
}

/*
 * Questa funzione si occupa di svolgere il parsing dell'operatore AND logico.
 * operatore [&&]
 */

std::unique_ptr<Expr> Parser::parseLogicalAnd()
{
    auto left = parseComparison();

    while(check(TokenType::LogicalAnd))
    {
        TokenType op = advance().type;
        auto right = parseComparison();

        auto binExpr = make_unique_expr<BinaryExpr>();
        binExpr->op = op;
        binExpr->left = std::move(left);
        binExpr->right = std::move(right);
        left = std::move(binExpr);
    }

    return left;
}

/*
 * Questa funzione si occupa di svolgere il parsing delle espressioni
 * contenenti operatori di confronto [ >, <, >=, <=, ==, != ].
 */

std::unique_ptr<Expr> Parser::parseComparison()
{
    auto left = parseMathExpression();

    while (check(TokenType::EqualEqual) || check(TokenType::Less) || check(TokenType::Greater)
           || check(TokenType::LessEqual) || check(TokenType::GreaterEqual) || check(TokenType::NotEqual))
    {
        TokenType op = advance().type;
        auto right = parseMathExpression();

        auto binExpr = make_unique_expr<BinaryExpr>();
        binExpr->op = op;
        binExpr->left = std::move(left);
        binExpr->right = std::move(right);
        left = std::move(binExpr);
    }

    return left;
}

/*
 * Funzione di parsing delle espressioni matematiche.
 * Questa funzione si occupa di avviare il parsing delle espressioni, richiamando anche sottofunzioni
 * con scopo ricorsivo (per rispettare precedenze di operatori matematici).
 * Questo blocco corrisponde quindi al livello più alto di lettura di un'espressione matematica e,
 *  di conseguenza, al livello più basso di precedenza matematica (poichè è il primo ad essere letto).
 */

std::unique_ptr<Expr> Parser::parseMathExpression()
{
    auto left = parseTerm();
    
    // Livello più basso di precedenza matematica [+ , -]
    while(check(TokenType::Plus) || check(TokenType::Minus))
    {
        TokenType op = advance().type; //consuma l'operatore
        auto right = parseTerm();
        
        // operazione binaria che unisce il calcolo di un operando destro e sinistro
        auto binaryExpr = make_unique_expr<BinaryExpr>();
        binaryExpr->op = op;
        binaryExpr->left = std::move(left);
        binaryExpr->right = std::move(right);
        
        left = std::move(binaryExpr); //la variabile viene utilizzata come ritorno.        
    }
    
    return left;
}

/*
 * Funzione di parsing dei termini di un'espressione.
 * Questa funzione si occupa di eseguire il parsing dei termini di un'espressione, quindi 
 * delle componenti di un'espressione con un livello di annidamento.
 * Per termine si intende una coppia di fattori uniti da un'operazione, questa funzione risolve
 * quell'operazione, che per corrisponde ad un livello di precedenza matematica superiore al precedente.
 */

std::unique_ptr<Expr> Parser::parseTerm()
{
    auto left = parseFactor();
    
    // Livello superiore di precedenza matematica [* , /, %]
    while(check(TokenType::Star) || check(TokenType::Slash) || check(TokenType::Percent))
    {
        TokenType op = advance().type; //consuma l'operatore
        auto right = parseFactor();
        
        //costruzione di un'altra espressione binaria annidata
        auto binaryExpr = make_unique_expr<BinaryExpr>();
        binaryExpr->op = op;
        binaryExpr->left = std::move(left);
        binaryExpr->right = std::move(right);
        
        left = std::move(binaryExpr);
    }
    
    return left;
}

/*
 * Funzione di parsing dei fattori di un termine.
 * Questa funzione si occupa di eseguire il parsing dei singoli fattori di un'espressione, che sono le
 * componenti più annidate di un'espressione, corrispondenti al livello più alto di precedenza matematica.
 * Questa funzione genera la ricorsione nel processo di parsing delle espressioni, poichè richiama funzioni
 * a livelli più esterni in caso di operatori come parentesi.
 * In questo blocco viene eseguita anche la gestione degli errori di sintassi.
 */

std::unique_ptr<Expr> Parser::parseFactor()
{

    // Numeri letterali
    if(check(TokenType::IntegerLiteral) || check(TokenType::DoubleLiteral))
    {
        return parseIntegerLiteralExpr();
    }

    // Stringhe letterali
    else if(check(TokenType::StringLiteral))
    {
        return parseStringLiteralExpr();
    }

    // Char letterali
    else if(check(TokenType::CharLiteral))
    {
        return parseCharLiteralExpr();
    }

    // Booleano Letterale
    else if(check(TokenType::BoolLiteral))
    {
        return parseBoolLiteralExpr();
    }

    // Array Literal
    else if(check(TokenType::LBracket))
    {
        return parseArrayLiteralExpr();
    } 

    // Nullptr literal
    else if(check(TokenType::NullptrKeyword))
    {
        advance();
        return make_unique_expr<NullptrLiteralExpr>();
    }

    // Expr che può essere qualified
    else if(check(TokenType::Identifier)) 
    {
        auto nameInfo = resolveQualifiedName();

        auto primary = check(TokenType::LParen)
                ? parseFunctionCallExpr(nameInfo)
                : parseVariableExpr(nameInfo);

        return parsePostfix(std::move(primary));
    }
    
    // Parentesi
    else if(check(TokenType::LParen))
    {
        advance(); //consuma il token '('

        auto expr = parseExpr(); //call ricorsiva
        expect(TokenType::RParen, true);
        return parsePostfix(std::move(expr));
    }

    // Operatori unari - il + è considerato solo per non generare errore
    else if(check(TokenType::Minus) || check(TokenType::Plus) || check(TokenType::LogicalNot) 
            || check(TokenType::Ampersand) || check(TokenType::Star))
    {
        return parseUnaryOpExpr();
    }

    // Errori di sintassi
    else {
        errorLog->addError("Parse error. Expected a factor, received a different token. token: " +
                               typeToString(tokens.at(currentPos).type), peek().position);
        recoveryHandler.skipToken();
        auto error = make_unique_expr<ErrorExpr>();
        return error;
    }

    return nullptr;
}

/*
 * Le seguenti funzioni sono helper che racchiudono la logica di parsing delle singole
 * espressioni analizzate dentro a parseFactor.
 */

std::unique_ptr<Expr> Parser::parseIntegerLiteralExpr()
{
    Token t = advance();

    auto numberExpr = make_unique_expr<NumberExpr>();
    numberExpr->value = t.numericValue;
    numberExpr->isInteger = (t.type == TokenType::IntegerLiteral);
    return numberExpr;
}

std::unique_ptr<Expr> Parser::parseStringLiteralExpr()
{
    std::string lexeme = advance().lexeme;

    if(lexeme.empty()) {
        errorLog->addError("could not convert \"\" (empty char list) to an array of type char[]", peek().position);
        return make_unique_expr<ErrorExpr>();
    }

    auto arrStr = make_unique_expr<LiteralArrayExpr>();
    arrStr->type = ArrayType(PrimitiveType::Char, lexeme.size());
        
    for(const char c : lexeme) {
        auto charExpr = make_unique_expr<CharExpr>();
        charExpr->value = c;
        arrStr->elements.push_back(std::move(charExpr));
    }

    return arrStr;
}

std::unique_ptr<Expr> Parser::parseCharLiteralExpr()
{
    std::string ch_str = advance().lexeme; //stringa con un carattere

    auto charExpr = make_unique_expr<CharExpr>();
    charExpr->value = ch_str.at(0); //estrazione char
    return charExpr;
}

std::unique_ptr<Expr> Parser::parseBoolLiteralExpr()
{
    std::string lexeme = advance().lexeme; //consuma il token valore
    bool val;

    if(keywords.contains(lexeme)) {
        //valore assegnato come "true" o "false"
        val = lexeme == "true" ? true : false;
    } else {
        //valore assegnato come 0 o 1
        val = lexeme == "1" ? true : false;
    }

    auto boolExpr = make_unique_expr<BooleanExpr>();
    boolExpr->value = val;
    return boolExpr;
}

std::unique_ptr<Expr> Parser::parseArrayLiteralExpr()
{
    advance(); //consuma [

    auto arr = make_unique_expr<LiteralArrayExpr>();

    while(!check(TokenType::RBracket) && !isAtEnd()) 
    {
        arr->elements.push_back(parseExpr());
        if(!check(TokenType::RBracket)) expect(TokenType::Comma, true);
    }
    expect(TokenType::RBracket, true);

    return arr;
}

std::unique_ptr<Expr> Parser::parseFunctionCallExpr(QualifiedName nameInfo)
{
    auto call = make_unique_expr<CallExpr>();

    call->name = nameInfo.name;
    call->qualifiers = nameInfo.qualifiers;
    expect(TokenType::LParen, true);

    std::vector<std::unique_ptr<Expr>> args;

    while(!check(TokenType::RParen) && !isAtEnd())
    {
        args.push_back(parseExpr());

        if(!check(TokenType::RParen)) expect(TokenType::Comma, true); // consuma ',' se c'è un altro argomento
    }
    expect(TokenType::RParen, true);

    call->args = std::move(args);
    return call;
}

std::unique_ptr<Expr> Parser::parseVariableExpr(QualifiedName nameInfo)
{
    auto variableExpr = make_unique_expr<VariableExpr>();
    variableExpr->name = nameInfo.name;
    variableExpr->qualifiers = nameInfo.qualifiers;
    return variableExpr;
}

std::unique_ptr<Expr> Parser::parseUnaryOpExpr()
{
    TokenType op = advance().type; //es. '+', '-', '!'

    auto unaryExpr = make_unique_expr<UnaryExpr>();
    unaryExpr->op = op;
    unaryExpr->operand = parseFactor(); //call ricorsiva
    return unaryExpr;
}

/*
 * Parsing postfix
 * Questa espressioni possono trovarsi concatenate ad altre espressioni.
 * Per tanto, il parsing deve essere eseguito partendo da un'espressione primaria
 * che viene utilizzata come base per altre espressioni, se ve ne si trovano di concatenate.
 * Il tutto è gestito dall'helper parsePostfix, che appunto prende l'espressione primaria come
 * parametro e richiama il parsing delle espressioni che vi sono collegate.
 * 
 * es.  struct.member[i].submember = x; 
 */

std::unique_ptr<Expr> Parser::parsePostfix(std::unique_ptr<Expr> expr)
{
    while(true)
    {
        if(check(TokenType::LBracket))
            expr = parseArrayAccessExpr(std::move(expr));
        else if(check(TokenType::Dot))
            expr = parseObjectAccessExpr(std::move(expr));
        else
            return expr;
    }
}

// parte aspettandosi un token '[', la base è l'array a cui si accede
std::unique_ptr<Expr> Parser::parseArrayAccessExpr(std::unique_ptr<Expr> base)
{
    advance(); // [

    auto arrAccess = make_unique_expr<ArrayAccessExpr>();
    arrAccess->base = std::move(base);
    arrAccess->index = parseExpr();
    expect(TokenType::RBracket, true);

    return arrAccess;
}

// parte aspettandosi un token '.', la base è l'instanza a cui si accede
std::unique_ptr<Expr> Parser::parseObjectAccessExpr(std::unique_ptr<Expr> base)
{
    advance(); // .

    std::string member = peek().lexeme;
    if(!expect(TokenType::Identifier))
        return make_unique_expr<ErrorExpr>();

    auto access = make_unique_expr<ObjectAccessExpr>();
    access->instance = std::move(base);
    access->member = std::move(member);

    return access;
}

