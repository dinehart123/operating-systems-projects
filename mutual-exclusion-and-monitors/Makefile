# Ethan Dinehart
# 132223790

CXX=g++ 														

CXXFLAGS=-std=c++11 -Wall -Wextra -pthread -g

OBJS= main.o producer.o  consumer.o log.o				

PROGRAM = carassembly										

$(PROGRAM): $(OBJS)												
	$(CXX) -o $(PROGRAM) $^

main.o : main.cpp producer.h consumer.h shared.h car_assembly.h log.h 			
	$(CXX) $(CXXFLAGS) -c main.cpp

producer.o : producer.cpp producer.h shared.h car_assembly.h log.h
	$(CXX) $(CXXFLAGS) -c producer.cpp

consumer.o : consumer.cpp consumer.h shared.h car_assembly.h log.h
	$(CXX) $(CXXFLAGS) -c consumer.cpp	

log.o : log.cpp log.h car_assembly.h
	$(CXX) $(CXXFLAGS) -c log.cpp	

test1: $(PROGRAM)
	./$(PROGRAM) -n 100 -s 10 -u 12 -a 12 -p 18 -f 15

test2: $(PROGRAM)
	./$(PROGRAM) -u 2 -s 4 -a 1 -p 5

test3: $(PROGRAM)
	./$(PROGRAM) -u 2 -s 8 -a 1 -p 1

test4: $(PROGRAM)
	./$(PROGRAM) -u 0 -s 2 -a 5 -p 4

test5: $(PROGRAM)
	./$(PROGRAM) -u 70 -s 0 -a 3 -p 7

test6: $(PROGRAM)
	./$(PROGRAM) -n 100 -s 4 -u 4 -a 4 -p 4 -f 2

test7: $(PROGRAM)
	./$(PROGRAM) -n 100 -s 4 -u 4 -a 4 -p 4 -f 20

test8: $(PROGRAM)
	./$(PROGRAM) -n 100 -s4 -u 4 -a 20 -p 20 -f 2

test9: $(PROGRAM)
	./$(PROGRAM) -n 200 -s 1 -u 1

clean : 														
	rm -f *.o $(PROGRAM)