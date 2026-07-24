// JsEngine.h - Lightweight JavaScript interpreter
#pragma once
#include "Node.h"
#include <string>
#include <map>
#include <vector>
#include <functional>
#include <memory>

class JsEngine {
public:
    JsEngine(Node* documentRoot);
    ~JsEngine() = default;

    void execute(const std::string& code);
    void setupDOMAPI();

private:
    Node* documentRoot;
    std::map<std::string, std::string> variables;
    std::map<std::string, std::function<void(const std::vector<std::string>&)>> functions;

    // Simple parser
    std::vector<std::string> tokenize(const std::string& code);
    void executeStatement(const std::string& statement);
    void executeFunctionCall(const std::string& funcName, const std::vector<std::string>& args);

    // DOM API functions
    void dom_getElementById(const std::vector<std::string>& args);
    void dom_setAttribute(const std::vector<std::string>& args);
    void dom_setStyle(const std::vector<std::string>& args);
    void dom_console_log(const std::vector<std::string>& args);
    void dom_appendChild(const std::vector<std::string>& args);
    void dom_removeChild(const std::vector<std::string>& args);
    void dom_createTextNode(const std::vector<std::string>& args);
    void dom_createElement(const std::vector<std::string>& args);
    std::string dom_fetch(const std::vector<std::string>& args);
    void dom_setTitle(const std::vector<std::string>& args);
    void dom_alert(const std::vector<std::string>& args);

    // Utilities
    std::string trim(const std::string& str);
    std::string unquote(const std::string& str);
    Node* findFirstNodeByTag(Node* root, const std::string& tagName);
    Node* findElementById(Node* root, const std::string& id);
    Node* findElementByVarName(const std::string& varName);
};
