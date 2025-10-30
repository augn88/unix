TARGET = myshell

all: $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean