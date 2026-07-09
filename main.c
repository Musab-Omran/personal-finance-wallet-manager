#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*
   Macro Constants (#define): Preprocessor directives: #define is used to define constants or
   macros that are replaced by the preprocessor before the program is compiled.
*/

/*
sample data

USD#//#4#//#SALARY#//#SCHOLARSHIP#//#FOOD#//#TRANSPORTS
1#//#Income#//#SALARY#//#10000.000000#//#2022-02-01
2#//#Income#//#SALARY#//#10000.000000#//#2020-02-29
3#//#Income#//#SCHOLARSHIP#//#1000.000000#//#2022-02-09
4#//#Income#//#SALARY#//#4000.000000#//#2022-02-01
5#//#Income#//#SALARY#//#2500.000000#//#2021-01-01
6#//#Income#//#SCHOLARSHIP#//#4000.000000#//#2023-01-01
7#//#Expense#//#FOOD#//#2000.000000#//#2024-01-01
8#//#Expense#//#TRANSPORTS#//#400.000000#//#2022-02-03
*/



#define MAX_CATEGORY_NAME 100

char* DELIM = "#//#";

//define the enums for making options contained and easy access and to reduce errors
typedef enum { Income = 1, Expense = 2 } EntryType;
typedef enum { Load_DB = 1, Show_Entries = 2, Add_Entry = 3, Edit_Entry = 4, Delete_Entry = 5, Category_Menu = 6, View_Summary = 7, Time_Based_Report = 8, Save_DB = 9, Exit = 10 } enMainMenuOptions;
typedef enum { Show_Categories = 1, Add_Category = 2, Edit_Category = 3, Delete_Category = 4, Back_To_Main_Menu = 5 } enCategoryMenu;

//define data structure we will use over the program
typedef struct { int Year; int Month; int Day; } stDate;
typedef struct { int ID; EntryType Type; stDate Date; double Amount; char Category[100]; } stEntry;
typedef struct { char* Category; double Amount; } stCategorySummary;


// this structure is for combining the variables we  will need along the program
typedef struct {
    char DBPath[50];
    char Currency[10];
    int IDCount;
    int entryCount;
    int numOfCategories;
    char **CategoryString;
    stEntry *vEntries;
} WalletMainVariables;

// define the declaration of functions because we will call them before even writing them
void ShowMainMenuOptions(WalletMainVariables *MainVariables);
void ShowCategoryMenu(WalletMainVariables *MainVariables);

void ensureTxtExtension(char *path);
char* ReadCategoryAndValidate(WalletMainVariables *MainVariables);
char* ReadCategory(char* message);
double ReadDoubleAmountNumberBetween(const char *msg,char *ErrorMessage);


        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /////////////////////////////// Initialize and Free Memory code ////////////////////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void Initialize_Categories(WalletMainVariables *MainVariables) {

    const char *defaultCategories[] = {"SALARY", "SCHOLARSHIP", "FOOD", "TRAVEL"};

    MainVariables->numOfCategories = sizeof(defaultCategories) / sizeof(defaultCategories[0]);

    MainVariables->CategoryString = (char **)malloc(MainVariables->numOfCategories * sizeof(char *));

    for (int i = 0; i < MainVariables->numOfCategories; i++) {

        MainVariables->CategoryString[i] = (char *)malloc(strlen(defaultCategories[i]) + 1);
        strcpy(MainVariables->CategoryString[i], defaultCategories[i]);
    }
    MainVariables->numOfCategories = 4;
}

void AllocateMemoryForvEntries(WalletMainVariables *MainVariables){
    MainVariables->entryCount = 0;
    MainVariables->vEntries = (stEntry *)malloc(MainVariables->entryCount * sizeof(stEntry));
    if (MainVariables->vEntries == NULL) {
        perror("Failed to allocate memory for entries");
        return;
    }
}

void FreeCategories(WalletMainVariables *MainVariables) {
    for (int i = 0; i < MainVariables->numOfCategories; i++) {
        free(MainVariables->CategoryString[i]);  // Free each string
    }
    free(MainVariables->CategoryString);  // Free the array of pointers
}

void FreeEntries(WalletMainVariables *MainVariables) {
    if (MainVariables->vEntries != NULL) {
        free(MainVariables->vEntries);  // Deallocate memory for the entries array
        MainVariables->vEntries = NULL; // Avoid dangling pointer (with garbage value)
        MainVariables->entryCount = 0;  // Reset entry count
        printf("Entries freed successfully.\n");
    } else {
        printf("No entries to free.\n");
    }
}


        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////// Save to Text File Code(Write in Text File) ////////////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


void Save(WalletMainVariables *MainVariables) {

    FILE *file = fopen(MainVariables->DBPath, "w");// we used w for write and it means write r means read

    if (file == NULL) {
        printf("Error opening file");
        return;
    }

    fprintf(file, "%s%s%d", MainVariables->Currency, DELIM, MainVariables->numOfCategories);

    for (int i = 0; i < MainVariables->numOfCategories; i++)
        fprintf(file, "%s%s%s", DELIM, MainVariables->CategoryString[i], (i == MainVariables->numOfCategories - 1) ? "\n" : "");

    for (int i = 0; i < MainVariables->entryCount; i++) {

        fprintf(file, "%d%s%s%s%s%s%.6f%s%04d-%02d-%02d\n", MainVariables->vEntries[i].ID, DELIM, MainVariables->vEntries[i].Type == Income ? "Income" : "Expense", DELIM, MainVariables->vEntries[i].Category, DELIM, MainVariables->vEntries[i].Amount, DELIM, MainVariables->vEntries[i].Date.Year, MainVariables->vEntries[i].Date.Month, MainVariables->vEntries[i].Date.Day);
    }

    fclose(file);
}


        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////// Read From The Text File To the Dynamic Array    ///////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


void ReadFirstLine(char *line, WalletMainVariables *MainVariables) {
    line[strcspn(line, "\n")] = 0; // remove trailing newline from the input line.

    char *token = strtok(line, DELIM);
    strcpy(MainVariables->Currency, token);

    token = strtok(NULL, DELIM);
    MainVariables->numOfCategories = atoi(token);

    // Allocate or reallocate memory for CategoryString based on numOfCategories.
    MainVariables->CategoryString = (char **)realloc(MainVariables->CategoryString, MainVariables->numOfCategories * sizeof(char *));
    if (MainVariables->CategoryString == NULL) {
        perror("Failed to allocate memory for categories");
        exit(EXIT_FAILURE);
    }


    for (int i = 0; i < MainVariables->numOfCategories; i++) {
        token = strtok(NULL, DELIM);
        if (token == NULL) {
            fprintf(stderr, "Error: Insufficient category data in input line\n");
            exit(EXIT_FAILURE);
        }

        MainVariables->CategoryString[i] = (char *)malloc(strlen(token) + 1); // Allocate memory for the category.
        if (MainVariables->CategoryString[i] == NULL) {
            perror("Failed to allocate memory for a category string");
            exit(EXIT_FAILURE);
        }

        strcpy(MainVariables->CategoryString[i], token);
    }
}

void Load(WalletMainVariables *MainVariables) {
    FILE *file = fopen(MainVariables->DBPath, "r");

    if (file == NULL) {
        file = fopen(MainVariables->DBPath, "w");

        while(file == NULL) {//won't exit till file is written right
            perror("Error creating file\n");
            printf("%s","\nEnter A Correct Full Path!!!\n");
            scanf("%s",MainVariables->DBPath);
            ensureTxtExtension(MainVariables->DBPath);//will make the path at end .txt if it is not
            return;
        }

        fclose(file);   //we close the program after finishing for data intgreity and resource management

        file = fopen(MainVariables->DBPath, "r");
        if (file == NULL) {
            perror("Error reopening file");
            return;
        }
    }

    char line[256];

    if (fgets(line, sizeof(line), file))
        ReadFirstLine(line, MainVariables);  //we read the first line in different way since it contain the variables we will use over the program and because it is the only different line

    while (fgets(line, sizeof(line), file)) {

        stEntry entry;

        char type[100];
        line[strcspn(line, "\r\n")] = 0;

        char formatString[200];
        sprintf(formatString, "%%d%s%%9[^#]%s%%49[^#]%s%%lf%s%%d-%%d-%%d", DELIM, DELIM, DELIM, DELIM);

        int count = sscanf(line, formatString, &entry.ID, type, entry.Category, &entry.Amount, &entry.Date.Year, &entry.Date.Month, &entry.Date.Day);


        if (count == 7) {
            entry.Type = (strcmp(type, "Income") == 0) ? Income : Expense;
            AddEntry(entry, MainVariables);  // Dynamically resize and add the entry
        } else
            printf("Error parsing line: %s\n", line);
    }
    fclose(file);
}



        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        /////////////////////////      Entry Related Code  And Options Form 2 To 5    //////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void AddEntry(stEntry entry, WalletMainVariables *MainVariables) {
    // Increment entryCount BEFORE resizing
    int newCount = MainVariables->entryCount + 1;

    // Reallocate memory for the new size
    stEntry* temp = (stEntry *)realloc(MainVariables->vEntries, newCount * sizeof(stEntry));
    if (temp == NULL) {
        perror("Failed to allocate memory for entries");
        return;
    }

    // Update pointer and entryCount
    MainVariables->vEntries = temp;
    MainVariables->entryCount = newCount;

    // Assign the new entry
    entry.ID = ++MainVariables->IDCount;  // Increment IDCount and assign to entry.ID
    MainVariables->vEntries[MainVariables->entryCount - 1] = entry;  // Add entry at the new last index
}

void DeleteEntry(int ID, WalletMainVariables *MainVariables) {
    int found = 0;

    for (int i = 0; i < MainVariables->entryCount; ++i) {
        if (MainVariables->vEntries[i].ID == ID) {
            // Shift remaining entries
            memmove(&MainVariables->vEntries[i], &MainVariables->vEntries[i + 1], (MainVariables->entryCount - i - 1) * sizeof(stEntry));
            --MainVariables->entryCount;  // Reduce the count of entries
            found = 1;
            break;
        }
    }

    if (found) {
        // Resize the memory to free unused space
        stEntry* temp = (stEntry *)realloc(MainVariables->vEntries, MainVariables->entryCount * sizeof(stEntry));
        if (temp == NULL && MainVariables->entryCount > 0) {
            perror("Failed to resize memory after deleting entry");
            exit(EXIT_FAILURE);
        }
        MainVariables->vEntries = temp;  // Update pointer after resizing
        printf("The Entry Deleted Successfully!\n");
    } else {
        printf("The Entry Does Not Exist!\n");
    }
}

stEntry ReadEntry(WalletMainVariables *MainVariables) {

        stEntry entry;  // we will fill data into this variable
        char s1[11];

        entry.Type = (EntryType) ReadNumberBetween(1, 2, "Enter Entry Type (1 for INCOME, 2 for EXPENSE): ","Try Again (1 for INCOME, 2 for EXPENSE): ");
        printf("");

        int choice = ReadNumberBetween(1, 2, "Choose From The Existed Categories Or Add New One (1 or 2)","Try Again (1 for Choosing, 2 for Add New One): ");

        if(choice == 1){

            printf("Enter Category From The Following Categories: ");
            PrintCategories(MainVariables);
            strcpy(entry.Category, ReadCategoryAndValidate(MainVariables));

        } else{

            strcpy(entry.Category,ReadCategory("Enter Category Name: "));
            toUpperCase(entry.Category);
            AddCategory(entry.Category, MainVariables);
        }


        // Clears the input buffer
        fflush(stdin);



        char message[50] = "Enter Amount In ";
        strcat(message, MainVariables->Currency);
        strcat(message, ": ");


        entry.Amount = ReadDoubleAmountNumberBetween(message, "Invalid Amount, Enter again:\n");

        do {

            printf("Enter Date (YYYY-MM-DD): ");
            scanf("%s", s1);
            if (!isValidDateFormat(s1))
                printf("The format you have entered is wrong. Please use YYYY-MM-DD.\n");
         } while (!isValidDateFormat(s1));

         sscanf(s1, "%d-%d-%d", &entry.Date.Year, &entry.Date.Month, &entry.Date.Day);
         return entry;
}

int Read_ID(WalletMainVariables *MainVariables) {// read number between make sure it is in the entries

    int id = ReadNumberBetween(1, MainVariables->IDCount,"Enter the ID of the Entry You Want To Edit? " , "The ID does not exist, Enter Another ID :-) ");
    return id;
    }

void EditEntry(WalletMainVariables *MainVariables) {

    int id = Read_ID(MainVariables);

    printf("Enter The Entry New Data: \n");
    stEntry newEntry = ReadEntry(MainVariables);

    int found = 0;// for print if not found(if found = 0)
    newEntry.ID=id;// make new entry = the already entered id

    for (int i = 0; i < MainVariables->entryCount; ++i)
        if (MainVariables->vEntries[i].ID == id) {

            MainVariables->vEntries[i] = newEntry;
            found = 1;
            printf("Entry with ID %d has been updated.\n", id);
            break;
        }

    if (!found)
        printf("Entry with ID %d not found.\n", id);

}

// print the line of one record
void PrintEntryLine(const stEntry *entry, WalletMainVariables *MainVariables) {
        printf("%-10d%-15s%-15s%.2f %s      %04d-%02d-%02d\n", entry->ID, entry->Type == Income ? "Income" : "Expense", entry->Category, entry->Amount, MainVariables->Currency, entry->Date.Year, entry->Date.Month, entry->Date.Day);

    }

void Print_All_Entries(const stEntry *Entries2, int numEntries, WalletMainVariables *MainVariables) {
    //print the line of all records within the sent array

    if(numEntries==0){
        printf("%s","\nThere Is No Entries\n");
        return;
    }

    printf("%-10s%-15s%-20s%-15s%-15s\n", "Entry ID", "Type", "Category", "Amount", "Date");
    printf("------------------------------------------------------------------------------\n");

    for (int i = 0; i < numEntries; i++)
       PrintEntryLine(&Entries2[i], MainVariables);
}



        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ////////////////////////////////////         Utility Code       ////////////////////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

double GetTotalOfTheType(EntryType type, stEntry* vEntries2, int entryCount2) {

    double sum = 0;

    for (int i = 0; i < entryCount2; ++i)
        sum += (vEntries2[i].Type == type)? vEntries2[i].Amount : 0;

    return sum;
}

void PrintNetBalance(stEntry* vEntries2, int entryCount2) {

     double x = (GetTotalOfTheType(Income,vEntries2,entryCount2) - GetTotalOfTheType(Expense,vEntries2,entryCount2));

     if (x>=0)
        printf("%s%.2lf%s","The Net balance is: ",fabs(x) ," And It is Positive!");
     else
        printf("%s%.2lf%s","The Net balance is: ",fabs(x) ," And It is Negative!");
}

int hasTxtExtension(const char *filename) {

    size_t len = strlen(filename);
    return (int)(len > 4 && strcmp(filename + len - 4, ".txt") == 0);
}

void ensureTxtExtension(char *path) {

    if (!hasTxtExtension(path))
        strcat(path, ".txt");
}

int isValidYear(int year) {
    // Ensure the year is 4 digits and between 1900 and 2030
    return (year >= 1900) ? 1 : 0;
}

int isValidDateFormat(const char* date) {
    int year, month, day;

    if (sscanf(date, "%4d-%2d-%2d", &year, &month, &day) != 3) {
        return 0;
    }

    if (!isValidYear(year)) {
        return 0;
    }

    if (month < 1 || month > 12) {
        return 0;
    }

    if (month == 2) {
        if ((year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) {
            return (day >= 1 && day <= 29); // Leap year
        } else {
            return (day >= 1 && day <= 28); // Non-leap year
        }
    } else if (month == 4 || month == 6 || month == 9 || month == 11) {
        return (day >= 1 && day <= 30);
    } else {
        return (day >= 1 && day <= 31);
    }
}

int ReadNumber(const char *msg, const char *ErrorMessage) {
    int Number;
    printf("%s", msg);

    while (1) {

        if (scanf("%d", &Number) == 1) {
            return Number;  // Successfully read a number, return it
        } else {
            scanf("%*s");  // Discard invalid input
                                            /*
                                        The format specifier "%*s" in scanf tells it to read a string from the input but discard it,
                                        meaning it reads and ignores any string input. The * symbol is a "suppress" flag
                                        that prevents scanf from assigning the input to any variable.
                                        */
            printf("%s", ErrorMessage);  // Print error message and prompt again
        }
    }
}

double ReadDoubleNumber(const char *msg, const char *ErrorMessage) {
    double Number;
    printf("%s", msg);

    while (1) {

        if (scanf("%lf", &Number) == 1) {
            return Number;  // Successfully read a number, return it
        } else {
            // Clears the input buffer
            fflush(stdin);

            printf("%s", ErrorMessage);  // Print error message and prompt again
        }
    }
}

int ReadNumberBetween(int From, int To, const char *msg,char *ErrorMessage) {

    int Number = ReadNumber(msg, "Invalid Number, Enter again:\n");

    // won't get out till we read number and this number is in the range we want
    while (!(Number<=To && Number>=From)){

        Number = ReadNumber(ErrorMessage,"Invalid Number, Enter again:\n");
    }

    return Number;
}

double ReadDoubleAmountNumberBetween(const char *msg,char *ErrorMessage) {

    double Number = ReadDoubleNumber(msg, "Invalid Amount, Enter again:\n");

    // won't get out till we read number and this number is in the range we want
    while (!(Number>=0.0)){

        Number = ReadDoubleNumber(ErrorMessage,"Invalid Amount, Enter again:\n");
    }

    return Number;
}

void DrawScreenHeader(const char *Title) {
    printf("\t\t\t\t______________________________________\n\n\t\t\t\t\t  %s\n\t\t\t\t______________________________________\n\n", Title);
}

void toUpperCase(char* str) {

     for (int i = 0; str[i] != '\0'; i++)
        str[i] = toupper(str[i]);
 }  //convert the string to upper case

stDate ConvertDateStringTostDate(const char* s1) {

    stDate Date;
    sscanf(s1, "%d-%d-%d", &Date.Year, &Date.Month, &Date.Day);
    return Date;
}

char* Read_Date(const char *message) {

    char *s1 = (char *)malloc(15 * sizeof(char));

    if (s1 == NULL) {
        printf("Memory allocation failed\n");
        exit(1);
    }
    printf("%s", message);
    scanf("%10s", s1);

    while (!isValidDateFormat(s1)) {

        printf("The Date You Have Entered Is Wrong \nEnter In This Format YYYY-MM-DD: ");
        scanf("%10s", s1);

    }
    return s1;
}



        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        ///////////////////////////////// ReadDBPath Related Code (Option 1) ///////////////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ReadYesOrNo(WalletMainVariables *MainVariables){

    char s1[100];
    printf("Do you have a File (DB) want to use? (yes/no)? ");
    scanf("%s", s1);
    toUpperCase(s1);

    int flag=1;
    while(flag){

    if (strcmp(s1,"YES")==0) {

        printf("Enter the full path of the file: ");
        scanf("%s", MainVariables->DBPath);
        ensureTxtExtension(MainVariables->DBPath);
        flag=0;
    }
     else if (strcmp(s1,"NO")==0){
        printf("A New File (DB) Will Be Created In The Same Path Of The Project If Already Does Not Exist.\n");
        flag=0;
     }
     else{
        printf("%s", "you must enter either yes or no, Do you have a File (DB) want to use? (yes/no)? ");
        scanf("%s", s1);
        toUpperCase(s1);
     }
    }
    strcpy(MainVariables->Currency ,"HUF");
}

void ReadDBPath(WalletMainVariables *MainVariables) {

    if(MainVariables->entryCount>0) {

        Save(MainVariables); // before we start the program it will save the previous data if it is already read or there is data
        printf("%s", "\nThe Current File Of The Program Data Has Been Saved!\n\n");

    }

    Initialize_Categories(MainVariables);    // to initialize categories with default values if not existed
    strcpy(MainVariables->DBPath, "EntriesDB.txt");

    ReadYesOrNo(MainVariables); //to check if the input is yes or no if not read it again

    MainVariables->IDCount = 0;
    //make the vEntries and entryCount empty
    MainVariables->vEntries = NULL;

    AllocateMemoryForvEntries(MainVariables); //to allocate or make specify memory for the array called vEntries which will contain the entries

    Load(MainVariables); // in both cases it will call this function and use the DBPath which have changed or have not according to the previous code

    printf("\nThe New File (DB) with the path ( %s ) Has Been Read Successfully :-)\n", MainVariables->DBPath);

    // this code is for making sure the enter either no or yes not any thing else
    int flag=1;
    char s1[100];
    do {
            printf("Do you want to enter currency rather than the existed one? (yes/no)? ");
            scanf("%s", s1);
            toUpperCase(s1);
        if (strcmp(s1,"YES")==0) {

            printf("Enter the currency you want to use :-) ");
            scanf("%3s", MainVariables->Currency);
            toUpperCase(MainVariables->Currency);
            flag=0;
        }
        else if(strcmp(s1,"NO")==0)
            flag=0;
        else
            printf("%s", "You Must Enter Either Yes Or No!!\n");
    }while(flag);
}



        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////// Show Category Main Menu Related Code (Option 6) ///////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void DisplayCategoryOptions() {

    printf("%30s1. Show Categories\n%30s2. Add Category\n%30s3. Edit Category\n%30s4. Delete Category\n%30s5. Back To Main Menu\n", "", "", "", "", "");
}

void BackToCategoryMenu(WalletMainVariables *MainVariables) {

    printf("\nPress Enter To Go Back To Category Menu... ");
    while(getchar()!='\n');// won't end till enter new line by pressing enter clearing buffer
    ShowCategoryMenu(MainVariables);
    }

void PrintCategories(WalletMainVariables *MainVariables) {
    printf("{ ");

    for (int i = 0; i < MainVariables->numOfCategories; ++i)
        printf("%s%s", MainVariables->CategoryString[i], i == MainVariables->numOfCategories - 1 ? " }\n" : ", ");
}

int IsCategoryExist(const char *Category, WalletMainVariables *MainVariables) {

    for (int i = 0; i < MainVariables->numOfCategories; i++)
        if(strcmp(MainVariables->CategoryString[i], Category) == 0) return 1;

    return 0;
}

char* ReadCategoryAndValidate(WalletMainVariables *MainVariables) {  //make sure category is in the added categories

    static char s1[MAX_CATEGORY_NAME];

    while (1) {
        if (scanf("%49s", s1) != 1) {
            printf("Error reading input.\n");
            while (getchar() != '\n');
            continue;
        }

        while (getchar() != '\n');  // clean buffer to read with cleaned buffer since buffer if it is not cleaned may cause problem

        for (int i = 0; s1[i]; i++)
            s1[i] = toupper(s1[i]);

        if (IsCategoryExist(s1, MainVariables))
            break;
        else//if not found category then print not exist
            printf("The Category You Have Entered Does Not Exist\n");
        }

    return s1;
}



char* ReadCategory(char* message) {
    char* category = (char*)malloc(50 * sizeof(char));
    if (!category) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    printf("%s", message);

    // Clears the input buffer
    fflush(stdin);

    if (fgets(category, 50, stdin) != NULL) {
        // Remove trailing newline character if present
        size_t len = strlen(category);
        if (len > 0 && category[len - 1] == '\n') {
            category[len - 1] = '\0';
        }
        toUpperCase(category);

    } else {
        fprintf(stderr, "Error reading input\n");
        free(category);
        exit(1);
    }
    return category;
}

void AddCategory(char *category, WalletMainVariables *MainVariables) {

    MainVariables->CategoryString[MainVariables->numOfCategories] = (char *)malloc(strlen(category) + 1);

    if (MainVariables->CategoryString[MainVariables->numOfCategories] == NULL) {
        perror("Failed to allocate memory for category string");
        return;
    }

    while(IsCategoryExist(category, MainVariables)){

        strcpy(category,ReadCategory("\nThe Category You Have Entered Already Exists, Enter Another Category: "));
        toUpperCase(category);
    }

    strcpy(MainVariables->CategoryString[MainVariables->numOfCategories], category);
    MainVariables->numOfCategories++;

    printf("The Category Added Successfully!\n");
}

int DeleteCategory(const char *category, WalletMainVariables *MainVariables) {
    // Search for the category to delete
    for (int i = 0; i < MainVariables->numOfCategories; ++i) {
        if (strcmp(MainVariables->CategoryString[i], category) == 0) {
            // Free memory for the string being deleted
            free(MainVariables->CategoryString[i]);

            // Shift remaining pointers to the left
            for (int j = i; j < MainVariables->numOfCategories - 1; ++j) {
                MainVariables->CategoryString[j] = MainVariables->CategoryString[j + 1];
            }

            // Reduce the category count
            --MainVariables->numOfCategories;

            // Resize the array to reclaim unused space
            char **temp = (char **)realloc(MainVariables->CategoryString, MainVariables->numOfCategories * sizeof(char *));
            if (temp == NULL && MainVariables->numOfCategories > 0) {
                perror("Failed to resize memory after deleting category");
                return 0;
            }

            // Update the pointer after realloc
            MainVariables->CategoryString = temp;

            return 1;  // Successfully deleted
        }
    }

    // If no matching category was found, return 0
    return 0;
}


int UpdateCategory(const char* Category, const char* NewValue, WalletMainVariables *MainVariables) {

    // Copy the category and new value into temporary buffers to modify them
    char tempCategory[50], tempNewValue[50];
    strncpy(tempCategory, Category, 49);
    tempCategory[49] = '\0';  // Ensure null-termination
    strncpy(tempNewValue, NewValue, 49);
    tempNewValue[49] = '\0';  // Ensure null-termination

    // Convert both the category and the new value to uppercase
    toUpperCase(tempCategory);
    toUpperCase(tempNewValue);

    for (int i = 0; i < MainVariables->numOfCategories; i++) {
        if (strcmp(tempCategory, MainVariables->CategoryString[i]) == 0) {
            // Safely copy the new value into the existing category slot, ensuring no overflow
            strncpy(MainVariables->CategoryString[i], tempNewValue, 49);
            MainVariables->CategoryString[i][49] = '\0';  // Ensure null-termination
            return 1;  // Successfully updated
        }
    }

    return 0;  // Category not found
}



void EditCategory(char * oldCategory, WalletMainVariables *MainVariables) {


    char * newCategory = ReadCategory("Enter the new category name: ");   // if category added successfully will print message says that if not it print does not exits

    if(UpdateCategory(oldCategory, newCategory, MainVariables))
        printf("%s","The Category Edited Successfully!");
    else
        printf("\n%s\n","The Category Does not Exist :-(");
}

int IsCategoryExistInTheEntries(char* Category,stEntry* vEntries2, int* entryCount2) {

    for(int i=0;i<entryCount2;i++)
        if(strcmp(vEntries2[i].Category,Category)==0)
            return 1;

    return 0;
}

void ShowCategoryMenu(WalletMainVariables *MainVariables) {

     system("cls");

     DrawScreenHeader("Category Menu Screen");  //draw the header which we will use along the program too much

     DisplayCategoryOptions();  //display category options
     int MenuOption = ReadNumberBetween(1, 5, "Choose Option From 1 To 5: ", "The Number does not meet an option :-(\nTry again from 1 to 5: ");

     char* Category;// in case we the option is 3 or 4

     if(MenuOption!=5)  //if the option = 5 then don't clear the console screen
        system("cls");

     switch (MenuOption) {
        case Show_Categories:
                DrawScreenHeader("Show Categories Screen");
                PrintCategories(MainVariables);
                getchar();
                BackToCategoryMenu(MainVariables);
                break;
         case Add_Category:
                DrawScreenHeader("Add Category Screen");
                AddCategory(ReadCategory("Enter Category Name: "), MainVariables);
                BackToCategoryMenu(MainVariables);
                break;
         case Edit_Category:
                DrawScreenHeader("Edit Category Screen");
                Category=ReadCategory("Enter Old Category Name: ");
                if(!IsCategoryExistInTheEntries(Category,MainVariables->vEntries,MainVariables->entryCount))
                    EditCategory(Category, MainVariables);
                else
                    printf("%s","You Can't Edit The Category Since It Is Used In At Least One Entry!!");

                BackToCategoryMenu(MainVariables);
                break;
       case Delete_Category:
                DrawScreenHeader("Delete Category Screen");
                Category=ReadCategory("Enter Category Name: ");
                if (!IsCategoryExistInTheEntries(Category, MainVariables->vEntries, MainVariables->entryCount)){
                    if (DeleteCategory(Category, MainVariables))
                        printf("\n%s\n", "The Category has been deleted successfully :-)");
                    else
                        printf("\n%s\n", "The Category Does not Exist :-(");

                }
                else
                    printf("%s", "You Can't Edit The Category Since It Is Used In At Least One Entry!!");

                BackToCategoryMenu(MainVariables);
                break;
       case Back_To_Main_Menu:
                BackToMainMenu(MainVariables);
                break;
        }
}



        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //////////////////////////// View Summary Screen Related Code (Option 7) ///////////////////////////////////////////
        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// return category summary for the sent category in the sent array by making sure across all lines it sum the amount if the lines = the category name
stCategorySummary GetCategorySummary(const char* nCategory, stEntry* vTheEntries2, int entryCount2) {

    stCategorySummary summary;
    summary.Amount = 0; // Initialize Amount to 0

    for (int i = 0; i < entryCount2; i++) {
        if (strcmp(vTheEntries2[i].Category, nCategory) == 0) {
            summary.Amount += vTheEntries2[i].Amount;
        }
    }

    // Duplicate the string to avoid pointer issues
    summary.Category = strdup(nCategory);

    return summary;
}


void GetAllCategoriesSummary(stEntry* vEntries2, int entryCount2, stCategorySummary** TheArray, int* Size, WalletMainVariables* MainVariables) {

    *TheArray = NULL; // Initialize to NULL for safe realloc usage
    *Size = 0;

    for (int i = 0; i < MainVariables->numOfCategories; i++) {
        *TheArray = realloc(*TheArray, (*Size + 1) * sizeof(stCategorySummary));
        if (*TheArray == NULL) {
            perror("Memory allocation failed");
            exit(EXIT_FAILURE);
        }

        (*TheArray)[*Size] = GetCategorySummary(MainVariables->CategoryString[i], vEntries2, entryCount2);
        (*Size)++;
    }
}

        //check if it exist in the categories array that is sent as parameter
int IsExist(const char* category, const char categories[][MAX_CATEGORY_NAME], int size) {

    for (int i = 0; i < size; i++) {
        if (strcmp(category, categories[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

        // get the most entry that its type is expense
stCategorySummary GetMostExpense(stEntry* vEntries2, int entryCount2) {

    char** categories = NULL;
    int size = 0;

    // Collect unique categories of type "expense"
    for (int i = 0; i < entryCount2; i++) {
        if (vEntries2[i].Type == 2 && !IsExist(vEntries2[i].Category, categories, size)) {
            categories = realloc(categories, (size + 1) * sizeof(char*));
            if (categories == NULL) {
                perror("Memory allocation failed");
                exit(EXIT_FAILURE);
            }

            categories[size] = strdup(vEntries2[i].Category);
            size++;
        }
    }

    stCategorySummary largestCategory;
    largestCategory.Amount = 0.0;
    largestCategory.Category = NULL;

    // Find the category with the highest expense
    for (int i = 0; i < size; i++) {
        stCategorySummary category = GetCategorySummary(categories[i], vEntries2, entryCount2);
        if (largestCategory.Amount < category.Amount) {
            if (largestCategory.Category) {
                free(largestCategory.Category);
            }
            largestCategory = category;
        } else {
            free(category.Category);
        }
    }

    // Free the allocated memory for categories
    for (int i = 0; i < size; i++) {
        free(categories[i]);
    }
    free(categories);

    return largestCategory;
}

void ViewSummaryScreen(stEntry* vEntries2, int entryCount2, WalletMainVariables* MainVariables) {

    printf("%-20s %-15.2f\n%-20s %-15.2f\n\n",
           "\nThe Total Sum Of All Incomes:", GetTotalOfTheType(Income, vEntries2, entryCount2),
           "The Total Sum Of All Expenses:", GetTotalOfTheType(Expense, vEntries2, entryCount2));
    PrintNetBalance(vEntries2, entryCount2);

    stCategorySummary* TheArray = NULL; // Initialize to NULL
    int Size = 0;

    GetAllCategoriesSummary(vEntries2, entryCount2, &TheArray, &Size, MainVariables);

    if (Size > 0) {
        stCategorySummary largestCategory = GetMostExpense(vEntries2, entryCount2);

        printf("\n\nThe Category You Spend The Most is: %s And The Value You Spend in it is: %.2f\n\n",
               largestCategory.Category, largestCategory.Amount);

        free(largestCategory.Category);

        printf("%-20s%-15s\n%s\n", "Category", "Amount", "-----------------------------------");

        for (int i = 0; i < Size; ++i) {
            if (TheArray[i].Amount == 0) { // Skip categories with zero amount
                free(TheArray[i].Category);
                continue;
            }

            printf("%-20s%-15.2f\n", TheArray[i].Category, TheArray[i].Amount);
            free(TheArray[i].Category);
        }
    } else {
        printf("No categories found.\n");
    }

    free(TheArray); // Free the main array
}




    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //////////////////////////// Time Based Report Screen Related Code (Option 8) //////////////////////////////////////
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int IsDate1BeforeDate2(const stDate *Date1, const stDate *Date2) {
    return Date1->Year <= Date2->Year
    || (Date1->Year == Date2->Year && Date1->Month <= Date2->Month)
    || (Date1->Year == Date2->Year && Date1->Month == Date2->Month && Date1->Day <= Date2->Day);
    }

int IsDateBetweenDate1AndDate2(const stDate *Date0, const stDate *Date1, const stDate *Date2) {
    return (IsDate1BeforeDate2(Date1, Date0) && IsDate1BeforeDate2(Date0, Date2));
    }

stEntry* GetAllEntriesBetweenDate1AndDate2(const stDate *Date1, const stDate *Date2, int *numEntries, WalletMainVariables *MainVariables) {

    stEntry *entriesBetween = malloc(MainVariables->entryCount * sizeof(stEntry));
    *numEntries = 0;

    for (int i = 0; i < MainVariables->entryCount; i++)

        if (IsDateBetweenDate1AndDate2(&(MainVariables->vEntries[i].Date), Date1, Date2)) {

            entriesBetween[*numEntries] = MainVariables->vEntries[i];
            (*numEntries)++;

        }
    return entriesBetween;
 }

// making view summary according to the entries in the defined period
void TimeBasedReport(WalletMainVariables *MainVariables) {

    stDate Date1 = ConvertDateStringTostDate((Read_Date("Enter The Start Date Of The Period:\n")));
    stDate Date2 = ConvertDateStringTostDate((Read_Date("Enter The End Date Of The Period:\n")));

    int numEntries = 0;
    stEntry* EntriesWithinPeriod = GetAllEntriesBetweenDate1AndDate2(&Date1, &Date2, &numEntries, MainVariables);

    Print_All_Entries(EntriesWithinPeriod, numEntries, MainVariables);

    // if the dynamic array is not empty then will view summary else it will do
    // nothing by returning empty string which will not be used
    if(numEntries>0)
        ViewSummaryScreen(EntriesWithinPeriod,numEntries, MainVariables);

    free(EntriesWithinPeriod);
}



    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //////////////////////////////// Show Main Menu Options Related Functions //////////////////////////////////////////
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


void DisplayMainMenuOptions() {
    printf("%30s1. Load Database\n%30s2. Show Entries\n%30s3. Add Entry (Income / Expense)\n%30s4. Edit Entry\n%30s5. Delete Entry\n%30s6. Category Menu\n%30s7. View Summary (Total Income, Total Expenses, Balance)\n%30s8. Generate Time-Based Report\n%30s9. Save Database\n%30s10. Exit\n", "", "", "", "", "", "", "", "", "", "");
}

void BackToMainMenu(WalletMainVariables *MainVariables) {
    printf("\nPress Enter to go back to the main menu...");
    while(getchar()!='\n');
    getchar();
    ShowMainMenuOptions(MainVariables);
}

void ShowMainMenuOptions(WalletMainVariables *MainVariables) {

    system("cls");  //clear the console screen

    DrawScreenHeader("Main Menu Options");

    DisplayMainMenuOptions();   //function for print options
    int MenuOption = ReadNumberBetween(1, 10, "Choose Option From 1 To 10: ", "The Number does not meet an option :-(\n try again from 1 to 10: ");

    if(MenuOption!=10)  //in the last option we will exit the program and we don't want to clear the console screen
        system("cls");

    switch (MenuOption) {
        case 1:
            DrawScreenHeader("Read File (DB) Screen");
            ReadDBPath(MainVariables);
            BackToMainMenu(MainVariables);
            break;
        case 2:
            DrawScreenHeader("Show Entries Screen");
            Print_All_Entries(MainVariables->vEntries,MainVariables->entryCount, MainVariables);
            BackToMainMenu(MainVariables);
            break;
        case 3:
            DrawScreenHeader("Add Entry Screen");
            AddEntry(ReadEntry(MainVariables), MainVariables);
            BackToMainMenu(MainVariables);//after finishing back to this menu
            break;
        case 4:
            DrawScreenHeader("Edit Entry Screen");
            EditEntry(MainVariables);
            BackToMainMenu(MainVariables);
            break;
        case 5:
            DrawScreenHeader("Delete Entry Screen");
            DeleteEntry(ReadNumber("Enter ID to delete: ","Invalid ID Try Again :-("), MainVariables);
            BackToMainMenu(MainVariables);
            break;
        case 6:
            DrawScreenHeader("Category Menu Screen");
            ShowCategoryMenu(MainVariables);//take us to new menu
            BackToMainMenu(MainVariables);
            break;
        case 7:
            DrawScreenHeader("View Summary Screen");
            ViewSummaryScreen(MainVariables->vEntries, MainVariables->entryCount, MainVariables);
            BackToMainMenu(MainVariables);
            break;
        case 8:
            DrawScreenHeader("Time Based Report Screen");
            TimeBasedReport(MainVariables);//call time based report function
            BackToMainMenu(MainVariables);
            break;
        case 9:
            DrawScreenHeader("Save File(DB) Screen");
            Save(MainVariables);
            printf("The DB has been saved successfully :-)\n");
            BackToMainMenu(MainVariables);
            break;
        case 10:
            Save(MainVariables);//we will save the program by default when choose exit
            exit(0);
        }
}



int main() {

    WalletMainVariables MainVariables = {
        .DBPath = "EntriesDB.txt",
        .Currency = "HUF",
        .IDCount = 0,
        .entryCount = 0,
        .numOfCategories = 0,
        .CategoryString = NULL,
        .vEntries = NULL
    };

    ReadDBPath(&MainVariables);

    ShowMainMenuOptions(&MainVariables);

    FreeCategories(&MainVariables);
    FreeEntries(&MainVariables);

    return 0;
}
