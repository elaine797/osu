#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <raylib.h>

//single line comment
/*
multi-line
comments
follow along brocode's C tutorial
its 6hrs TwT

no strings in C language only char
*/
void functionWparameters(char name[], int age){
    printf("Happy Birthday %s!!\n", name);
    printf("You are %d years old.\n", age);
}
void variables(){
    printf("I like blue\n");
    printf("It's the color of the ocean\n");

    int age = 18;
    float gpa = 4.0;
    double pi = 3.14159265358979; //double data type for 15 to 16 digits after decimal
    char grade = 'A'; // use single quotes '' for characters
    char name[] = "Elaine"; // char array use "" double quotes
    bool isOnline = false;// true = 1, false = 0

    printf("You are %d years old\n", age); //%d format specifier for integer
    printf("Your gpa is %.2f\n", gpa); //%f format specifier for float
    printf("The value of pi is %.12lf \n", pi); //%lf long float specifier for double
    printf("Your grade is %c\n", grade); //%c format specifier for character
    printf("Hello %s\n", name); //%s format specifier for an array of characters

    if (isOnline){
        printf("You are ONLINE\n");
    }
    else{
        printf("You are OFFLINE\n");
    }
    printf("new line executes\n");
    
}

void digitalClock(){
    time_t rawtime = 0;
    struct tm * pTime = NULL;
    bool is_running = true;
    
    printf("DIGITAL CLOCK\n");

    while(is_running){
        time(&rawtime);
        pTime = localtime(&rawtime);

        printf("\r%02d:%02d:%02d", pTime->tm_hour, pTime->tm_min, pTime->tm_sec);


        sleep(1);

        
    }

}

int main(void){
    digitalClock();


    return 0;
}