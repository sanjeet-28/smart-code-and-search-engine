#include <iostream>
#include <vector>
#include <string>
#include "parser/CodeParser.h"

#define ASSERT_TRUE(expr, msg) \
    if (!(expr)) { \
        std::cerr << "   [FAIL] Assertion failed: " << #expr << " | " << msg \
                  << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

#define ASSERT_EQ(val1, val2, msg) \
    if ((val1) != (val2)) { \
        std::cerr << "   [FAIL] Assertion failed: " << #val1 << " == " << #val2 \
                  << " (Actual: " << (val1) << " vs Expected: " << (val2) << ") | " << msg \
                  << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        return false; \
    }

bool testCppParser() {
    std::cout << " - Testing C++ Parser..." << std::endl;
    ParsedDocument doc = CodeParser::parse("./tests/data/test_cpp.cpp");
    
    ASSERT_EQ(doc.language, "cpp", "C++ language routing failed");
    
    // Check class role
    ASSERT_TRUE(doc.tokens.count("mycoolclass"), "mycoolclass token missing");
    ASSERT_TRUE(doc.tokens["mycoolclass"].roles & ROLE_CLASS, "mycoolclass should have ROLE_CLASS");
    
    // Check variable roles
    ASSERT_TRUE(doc.tokens.count("count"), "count token missing");
    ASSERT_TRUE(doc.tokens["count"].roles & ROLE_VARIABLE, "count should have ROLE_VARIABLE");
    
    ASSERT_TRUE(doc.tokens.count("result"), "result token missing");
    ASSERT_TRUE(doc.tokens["result"].roles & ROLE_VARIABLE, "result should have ROLE_VARIABLE");

    // Check function role
    ASSERT_TRUE(doc.tokens.count("runprocess"), "runprocess token missing");
    ASSERT_TRUE(doc.tokens["runprocess"].roles & ROLE_FUNCTION, "runprocess should have ROLE_FUNCTION");

    // Check keyword role
    ASSERT_TRUE(doc.tokens.count("class"), "class keyword missing");
    ASSERT_TRUE(doc.tokens["class"].roles & ROLE_KEYWORD, "class should have ROLE_KEYWORD");
    ASSERT_TRUE(doc.tokens["double"].roles & ROLE_KEYWORD, "double should have ROLE_KEYWORD");

    return true;
}

bool testPythonParser() {
    std::cout << " - Testing Python Parser..." << std::endl;
    ParsedDocument doc = CodeParser::parse("./tests/data/test_python.py");
    
    ASSERT_EQ(doc.language, "python", "Python language routing failed");
    
    // Check class role
    ASSERT_TRUE(doc.tokens.count("pyrunner"), "pyrunner token missing");
    ASSERT_TRUE(doc.tokens["pyrunner"].roles & ROLE_CLASS, "pyrunner should have ROLE_CLASS");
    
    // Check function role
    ASSERT_TRUE(doc.tokens.count("execute_task"), "execute_task token missing");
    ASSERT_TRUE(doc.tokens["execute_task"].roles & ROLE_FUNCTION, "execute_task should have ROLE_FUNCTION");
    
    // Check variable roles
    ASSERT_TRUE(doc.tokens.count("iterations"), "iterations token missing");
    ASSERT_TRUE(doc.tokens["iterations"].roles & ROLE_VARIABLE, "iterations should have ROLE_VARIABLE");
    
    ASSERT_TRUE(doc.tokens.count("run_flag"), "run_flag token missing");
    ASSERT_TRUE(doc.tokens["run_flag"].roles & ROLE_VARIABLE, "run_flag should have ROLE_VARIABLE");

    return true;
}

bool testJavaParser() {
    std::cout << " - Testing Java Parser..." << std::endl;
    ParsedDocument doc = CodeParser::parse("./tests/data/test_java.java");
    
    ASSERT_EQ(doc.language, "java", "Java language routing failed");
    
    // Check class role
    ASSERT_TRUE(doc.tokens.count("javaapp"), "javaapp token missing");
    ASSERT_TRUE(doc.tokens["javaapp"].roles & ROLE_CLASS, "javaapp should have ROLE_CLASS");
    
    // Check variable roles
    ASSERT_TRUE(doc.tokens.count("status"), "status token missing");
    ASSERT_TRUE(doc.tokens["status"].roles & ROLE_VARIABLE, "status should have ROLE_VARIABLE");
    
    ASSERT_TRUE(doc.tokens.count("msg"), "msg token missing");
    ASSERT_TRUE(doc.tokens["msg"].roles & ROLE_VARIABLE, "msg should have ROLE_VARIABLE");

    // Check function role
    ASSERT_TRUE(doc.tokens.count("startapp"), "startapp token missing");
    ASSERT_TRUE(doc.tokens["startapp"].roles & ROLE_FUNCTION, "startapp should have ROLE_FUNCTION");

    return true;
}

bool testJsParser() {
    std::cout << " - Testing JavaScript Parser..." << std::endl;
    ParsedDocument doc = CodeParser::parse("./tests/data/test_js.js");
    
    ASSERT_EQ(doc.language, "javascript", "JS language routing failed");
    
    // Check class role
    ASSERT_TRUE(doc.tokens.count("jscomponent"), "jscomponent token missing");
    ASSERT_TRUE(doc.tokens["jscomponent"].roles & ROLE_CLASS, "jscomponent should have ROLE_CLASS");
    
    // Check function role
    ASSERT_TRUE(doc.tokens.count("render"), "render token missing");
    ASSERT_TRUE(doc.tokens["render"].roles & ROLE_FUNCTION, "render should have ROLE_FUNCTION");
    
    // Check variable roles
    ASSERT_TRUE(doc.tokens.count("title"), "title token missing");
    ASSERT_TRUE(doc.tokens["title"].roles & ROLE_VARIABLE, "title should have ROLE_VARIABLE");
    
    ASSERT_TRUE(doc.tokens.count("count"), "count token missing");
    ASSERT_TRUE(doc.tokens["count"].roles & ROLE_VARIABLE, "count should have ROLE_VARIABLE");

    return true;
}

bool runParserTests() {
    bool ok = true;
    ok = testCppParser() && ok;
    ok = testPythonParser() && ok;
    ok = testJavaParser() && ok;
    ok = testJsParser() && ok;
    return ok;
}
