# Ethan Dinehart
# 132223790

CXX=g++ 														

CXXFLAGS=-std=c++11 -Wall -Wextra -pthread	

OBJS= main.o dispatcher.o log.o					

PROGRAM = chargebay										

$(PROGRAM): $(OBJS)												
	$(CXX) -o $(PROGRAM) $^

main.o : main.cpp robot.h dispatcher.h log.h 			
	$(CXX) $(CXXFLAGS) -c main.cpp

dispatcher.o : dispatcher.cpp dispatcher.h robot.h log.h	
	$(CXX) $(CXXFLAGS) -c dispatcher.cpp

log.o : log.cpp log.h
	$(CXX) $(CXXFLAGS) -c log.cpp

clean : 														
	rm -f *.o $(PROGRAM)