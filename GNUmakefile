include Makefile
PROGRAM=$(ROOTNAME)$(HW)$(FOPTION)
$(PROGRAM): $(PROGRAM).c
	gcc -c -o $@.o $< -g -I.
	gcc -o $@ $@.o -g -I. -l pthread -lm
run: $(PROGRAM)
	./$(PROGRAM) $(RUNOPTIONS)
clean:
	rm -f $(PROGRAM) $(PROGRAM).o
