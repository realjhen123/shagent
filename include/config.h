#pragma once
#define LLAMACPP
//#define DEEPSEEK
#ifdef LLAMACPP
#define OPENAI_API_ROUTE "https://xhpc.home/llamacpp/v1/chat/completions"
#define API_KEY ""
#define LLM_MODEL ""
#elif defined(DEEPSEEK)
#define OPENAI_API_ROUTE "https://api.deepseek.com/chat/completions"
#define API_KEY "sk-"
#define LLM_MODEL "deepseek-flash"
#else
#define OPENAI_API_ROUTE ""
#define API_KEY ""
#define LLM_MODEL ""
#endif
#define DEV_MODE
