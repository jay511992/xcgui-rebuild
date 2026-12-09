#pragma once
#include <cstdint>
#include <string>

// Observes the actual borrowed native object; no image API is called here.
std::string DescribeFilePixels(std::intptr_t gdiplus, std::intptr_t wic);
void RetainFileWic(std::intptr_t wic);
unsigned ReleaseFileWic(std::intptr_t wic);
bool InitializeFileConsumerCom();
void UninitializeFileConsumerCom();
