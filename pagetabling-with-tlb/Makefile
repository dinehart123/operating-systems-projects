# Ethan Dinehart
# 132223790

CXX=g++ 														

CXXFLAGS=-std=c++11 -Wall -Wextra 	

OBJS= main.o pagetable.o  tlb.o tracereader.o log.o				

PROGRAM = gpummu										

$(PROGRAM): $(OBJS)												
	$(CXX) -o $(PROGRAM) $^

main.o : main.cpp pagetable.h tlb.h tracereader.h log.h 			
	$(CXX) $(CXXFLAGS) -c main.cpp

pagetable.o : pagetable.cpp pagetable.h
	$(CXX) $(CXXFLAGS) -c pagetable.cpp

tlb.o : tlb.cpp tlb.h
	$(CXX) $(CXXFLAGS) -c tlb.cpp	

tracereader.o : tracereader.cpp tracereader.h
	$(CXX) $(CXXFLAGS) -c tracereader.cpp	

log.o : log.cpp log.h
	$(CXX) $(CXXFLAGS) -c log.cpp

test: $(PROGRAM)
	./$(PROGRAM) trace.tr 8 8 4

test2: $(PROGRAM)
	./$(PROGRAM) -o bitmasks trace.tr 4 8 8

test3: $(PROGRAM)
	./$(PROGRAM) -n 30 -o offset trace.tr 8 8 4

test4: $(PROGRAM)
	./$(PROGRAM) -n 20 -o vpn2ppn trace.tr 6 4 8

test5: $(PROGRAM)
	./$(PROGRAM) -n 20 -o va2pa trace.tr 20

test6: $(PROGRAM)
	./$(PROGRAM) -n 20 -c 5 -o va2pa_tlb_ptwalk trace.tr 4 8 6

test7: $(PROGRAM)
	./$(PROGRAM) -n 8000 -o summary trace.tr 24

test8: $(PROGRAM)
	./$(PROGRAM) -n 150 -c 16 -o va2pa_tlb_ptwalk trace.tr 4 8 6

summary: $(PROGRAM)
	./$(PROGRAM) -c 8 -o summary trace.tr 10 10	

clean : 														
	rm -f *.o $(PROGRAM)