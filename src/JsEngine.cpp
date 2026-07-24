// JsEngine.cpp - Lightweight JavaScript interpreter
#include "JsEngine.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>

JsEngine::JsEngine(Node* documentRoot) : documentRoot(documentRoot) {
    setupDOMAPI();
}

std::string js_fetch_url_content(const std::string& url) {
    std::string command = "curl -L --max-time 12 --silent --show-error '" + url + "'";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) return "";
    std::string output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    const int exit_code = pclose(pipe);
    if (exit_code != 0) return "";
    return output;
}

void JsEngine::setupDOMAPI() {
    functions["getElementById"] = [this](const std::vector<std::string>& args) {
        dom_getElementById(args);
    };
    functions["setAttribute"] = [this](const std::vector<std::string>& args) {
        dom_setAttribute(args);
    };
    functions["setStyle"] = [this](const std::vector<std::string>& args) {
        dom_setStyle(args);
    };
    functions["console.log"] = [this](const std::vector<std::string>& args) {
        dom_console_log(args);
    };
    functions["appendChild"] = [this](const std::vector<std::string>& args) {
        dom_appendChild(args);
    };
    functions["removeChild"] = [this](const std::vector<std::string>& args) {
        dom_removeChild(args);
    };
    functions["createTextNode"] = [this](const std::vector<std::string>& args) {
        dom_createTextNode(args);
    };
    functions["createElement"] = [this](const std::vector<std::string>& args) {
        dom_createElement(args);
    };
    functions["fetch"] = [this](const std::vector<std::string>& args) {
        (void)dom_fetch(args);
    };
    functions["alert"] = [this](const std::vector<std::string>& args) {
        dom_alert(args);
    };
}

void JsEngine::execute(const std::string& code) {
    std::vector<std::string> statements;
    std::stringstream ss(code);
    std::string line;

    while (std::getline(ss, line, ';')) {
        line = trim(line);
        if (!line.empty()) {
            statements.push_back(line);
        }
    }

    for (const auto& stmt : statements) {
        executeStatement(stmt);
    }
}

void JsEngine::executeStatement(const std::string& statement) {
    std::string stmt = trim(statement);
    if (stmt.empty()) return;

    size_t eqPos = stmt.find('=');
    if (eqPos != std::string::npos && stmt.find("==") == std::string::npos) {
        std::string left = trim(stmt.substr(0, eqPos));
        std::string right = trim(stmt.substr(eqPos + 1));

        if (left.substr(0, 4) == "var ") {
            left = trim(left.substr(4));
        } else if (left.substr(0, 4) == "let ") {
            left = trim(left.substr(4));
        }

        if (left == "document.title" || left == "window.title") {
            dom_setTitle({unquote(right)});
            return;
        }

        size_t dotPos = left.find('.');
        if (dotPos != std::string::npos) {
            std::string objectName = trim(left.substr(0, dotPos));
            std::string propertyName = trim(left.substr(dotPos + 1));
            Node* element = findElementByVarName(objectName);
            if (element && (propertyName == "innerText" || propertyName == "textContent")) {
                element->text = unquote(right);
                return;
            }
        }

        if (right.find('(') != std::string::npos && right.find(')') != std::string::npos) {
            size_t parenPos = right.find('(');
            size_t endParen = right.rfind(')');
            std::string funcName = trim(right.substr(0, parenPos));
            std::string argsStr = right.substr(parenPos + 1, endParen - parenPos - 1);

            std::vector<std::string> args;
            std::stringstream argStream(argsStr);
            std::string arg;
            while (std::getline(argStream, arg, ',')) {
                arg = trim(arg);
                if (!arg.empty()) {
                    args.push_back(unquote(arg));
                }
            }

            if (funcName == "document.getElementById") {
                if (args.size() >= 1) {
                    std::string id = args[0];
                    Node* element = findElementById(documentRoot, id);
                    if (element) {
                        variables[left] = id;
                    }
                }
            } else if (funcName == "fetch") {
                variables[left] = dom_fetch(args);
            } else if (funcName == "alert") {
                dom_alert(args);
            } else if (funcName == "new WebSocket") {
                variables[left] = right;
            }
        } else {
            variables[left] = unquote(right);
        }
        return;
    }

    size_t parenPos = stmt.find('(');
    if (parenPos != std::string::npos) {
        size_t endParen = stmt.rfind(')');
        if (endParen != std::string::npos) {
            std::string funcName = trim(stmt.substr(0, parenPos));
            std::string argsStr = stmt.substr(parenPos + 1, endParen - parenPos - 1);

            std::vector<std::string> args;
            std::stringstream argStream(argsStr);
            std::string arg;
            while (std::getline(argStream, arg, ',')) {
                arg = trim(arg);
                if (!arg.empty()) {
                    args.push_back(unquote(arg));
                }
            }

            executeFunctionCall(funcName, args);
        }
    }
}

void JsEngine::executeFunctionCall(const std::string& funcName, const std::vector<std::string>& args) {
    // Handle method calls: obj.method(args)
    size_t dotPos = funcName.find('.');
    if (dotPos != std::string::npos) {
        std::string objName = trim(funcName.substr(0, dotPos));
        std::string methodName = trim(funcName.substr(dotPos + 1));

        // Handle document.getElementById
        if (objName == "document" && methodName == "getElementById") {
            if (args.size() >= 1) {
                std::string id = args[0];
                Node* element = findElementById(documentRoot, id);
                if (element) {
                    // Store element reference (simplified - use variable name from context)
                    variables["__currentElement"] = id;
                }
            }
        } 
        // Handle document.createElement
        else if (objName == "document" && methodName == "createElement") {
            dom_createElement(args);
        }
        // Handle console.log
        else if (objName == "console" && methodName == "log") {
            dom_console_log(args);
        } 
        // Handle element method calls (element.setAttribute, element.setStyle, element.appendChild, element.removeChild)
        else {
            // Check if objName is a stored element reference (variable containing element ID)
            Node* element = findElementByVarName(objName);
            if (element) {
                if (methodName == "setAttribute" && args.size() >= 2) {
                    element->setAttribute(args[0], args[1]);
                    std::cout << "[JS] Set attribute '" << args[0] << "' = '" << args[1] << "' on element '" << element->getId() << "'" << std::endl;
                } else if (methodName == "setStyle" && args.size() >= 2) {
                    element->style.props[args[0]] = args[1];
                    std::cout << "[JS] Set style '" << args[0] << "' = '" << args[1] << "' on element '" << element->getId() << "'" << std::endl;
                } else if (methodName == "appendChild" && args.size() >= 1) {
                    dom_appendChild({element->getId(), args[0]});
                } else if (methodName == "removeChild" && args.size() >= 1) {
                    dom_removeChild({element->getId(), args[0]});
                } else if ((methodName == "setText" || methodName == "setInnerText" || methodName == "setTextContent") && args.size() >= 1) {
                    element->text = args[0];
                    std::cout << "[JS] Set text on element '" << element->getId() << "'" << std::endl;
                }
            }
        }
    } else {
        // Direct function call
        if (functions.count(funcName)) {
            if (funcName == "createTextNode" && args.size() >= 1) {
                dom_createTextNode(args);
            } else {
                functions[funcName](args);
            }
        }
    }
}

void JsEngine::dom_getElementById(const std::vector<std::string>& args) {
    if (args.size() >= 1) {
        std::string id = args[0];
        Node* element = findElementById(documentRoot, id);
        if (element) {
            // Store reference in variable (simplified - use first arg as var name if provided)
            if (args.size() >= 2) {
                variables[args[1]] = id; // Store element ID
            } else {
                variables["__lastElement"] = id;
            }
        }
    }
}

void JsEngine::dom_setAttribute(const std::vector<std::string>& args) {
    if (args.size() >= 3) {
        std::string elementId = args[0];
        std::string attrName = args[1];
        std::string attrValue = args[2];
        Node* element = findElementById(documentRoot, elementId);
        if (element) {
            element->setAttribute(attrName, attrValue);
        }
    }
}

void JsEngine::dom_setStyle(const std::vector<std::string>& args) {
    if (args.size() >= 3) {
        std::string elementId = args[0];
        std::string propName = args[1];
        std::string propValue = args[2];
        Node* element = findElementById(documentRoot, elementId);
        if (element) {
            element->style.props[propName] = propValue;
        }
    }
}

void JsEngine::dom_console_log(const std::vector<std::string>& args) {
    for (const auto& arg : args) {
        std::cout << "[JS] " << arg << " ";
    }
    std::cout << std::endl;
}

void JsEngine::dom_setTitle(const std::vector<std::string>& args) {
    if (args.empty()) return;
    std::string title = args[0];
    Node* titleNode = findFirstNodeByTag(documentRoot, "title");
    if (titleNode) {
        titleNode->text = title;
    }
    variables["__documentTitle"] = title;
    std::cout << "[JS] Document title set to '" << title << "'" << std::endl;
}

void JsEngine::dom_alert(const std::vector<std::string>& args) {
    std::string message = args.empty() ? "" : args[0];
    std::cout << "[JS] Alert: " << message << std::endl;
}

std::string JsEngine::dom_fetch(const std::vector<std::string>& args) {
    if (args.empty()) return "";
    std::string url = args[0];
    std::string content = js_fetch_url_content(url);
    std::cout << "[JS] Fetched " << url << std::endl;
    variables["__lastFetchResult"] = content;
    return content;
}

void JsEngine::dom_createElement(const std::vector<std::string>& args) {
    if (args.size() >= 1) {
        std::string tagName = args[0];
        std::cout << "[JS] Created element: <" << tagName << ">" << std::endl;
        if (args.size() >= 2) {
            variables[args[1]] = tagName; 
        } else {
            variables["__lastCreatedElementTag"] = tagName;
        }
    }
}

void JsEngine::dom_appendChild(const std::vector<std::string>& args) {
    if (args.size() >= 2) {
        Node* parentElement = findElementByVarName(args[0]);
        std::string childVarName = args[1];

        if (parentElement) {
            // If childVarName is a tag name (e.g., from createElement), create a new element
            if (variables.count(childVarName) && variables[childVarName] == childVarName) {
                 auto newChild = std::make_unique<Node>(childVarName);
                 parentElement->addChild(std::move(newChild));
                 std::cout << "[JS] Appended new child <" << childVarName << "> to <" << parentElement->tag << ">" << std::endl;
            } else { 
                // For simplicity, if it's an existing element (identified by ID), just log the action.
                // A proper DOM would involve re-parenting unique_ptrs which is complex.
                std::cout << "[JS] Attempted to append existing child '" << childVarName << "' to <" << parentElement->tag << "> (simplified handling)" << std::endl;
            }
        }
    }
}

void JsEngine::dom_removeChild(const std::vector<std::string>& args) {
    if (args.size() >= 2) {
        Node* parentElement = findElementByVarName(args[0]);
        Node* childElement = findElementByVarName(args[1]);

        if (parentElement && childElement && childElement->parent == parentElement) {
            parentElement->children.erase(
                std::remove_if(parentElement->children.begin(), parentElement->children.end(), 
                               [&](const std::unique_ptr<Node>& node){ return node.get() == childElement; }),
                parentElement->children.end());
            std::cout << "[JS] Removed child <" << childElement->tag << "> from <" << parentElement->tag << ">" << std::endl;
        }
    }
}

void JsEngine::dom_createTextNode(const std::vector<std::string>& args) {
    if (args.size() >= 1) {
        std::string textContent = args[0];
        std::cout << "[JS] Created text node with content: \"" << textContent << "\"" << std::endl;
        if (args.size() >= 2) {
            variables[args[1]] = "__text_node__" + textContent; // Store a unique identifier for text node
        } else {
            variables["__lastCreatedTextNode"] = textContent;
        }
    }
}

Node* JsEngine::findFirstNodeByTag(Node* root, const std::string& tagName) {
    if (!root) return nullptr;
    if (root->tag == tagName) return root;
    for (const auto& child : root->children) {
        Node* result = findFirstNodeByTag(child.get(), tagName);
        if (result) return result;
    }
    return nullptr;
}

Node* JsEngine::findElementById(Node* root, const std::string& id) {
    if (!root) return nullptr;
    if (root->getId() == id) return root;

    for (const auto& child : root->children) {
        Node* result = findElementById(child.get(), id);
        if (result) return result;
    }
    return nullptr;
}

Node* JsEngine::findElementByVarName(const std::string& varName) {
    if (variables.count(varName)) {
        return findElementById(documentRoot, variables[varName]);
    }
    return nullptr;
}

std::string JsEngine::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, last - first + 1);
}

std::string JsEngine::unquote(const std::string& str) {
    std::string result = trim(str);
    if (result.size() >= 2 && 
        ((result[0] == '"' && result.back() == '"') ||
         (result[0] == '\'' && result.back() == '\''))) {
        return result.substr(1, result.size() - 2);
    }
    return result;
}
