all:
	g++ -o app.lnx source/main.cc -lraylib
	./app.lnx
