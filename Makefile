CXX = g++
CXXFLAGS = -g -O2

# 头文件目录
INC_DIRS = ./include \
           ./hardware/include
CXXFLAGS += $(addprefix -I, $(INC_DIRS))

# 源文件目录
SRC_DIRS = ./source \
           ./hardware/source

# 查找所有源文件
SRC = $(wildcard $(addsuffix /*.cpp, $(SRC_DIRS)))

# 生成目标文件列表
OBJ = $(SRC:.cpp=.o)

# 目标文件
TARGET = FocMotor
ifeq ($(OS),Windows_NT)
    TARGET := $(TARGET).exe
endif

# 默认目标
all: $(TARGET)

# 链接
$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

# 编译规则
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 运行
run: $(TARGET)
	./$(TARGET)

# 清理（使用rm命令，适用于Linux和Windows下的MinGW/MSYS2）
clean:
	rm -f $(TARGET)
	find $(SRC_DIRS) -name "*.o" -type f -delete

# 显示编译信息
info:
	@echo "Target: $(TARGET)"
	@echo "Source files: $(SRC)"

.PHONY: all run clean info