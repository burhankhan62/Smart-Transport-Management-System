
#include <iostream>
#include <string>

using namespace std;

int main()
{
    cout << "     SMART TRANSPORT MANAGEMENT SYSTEM\n\n";

    cout << "\nWelcome to Smart Transport System!\n";

    cout << "\nSystem Modules:\n";
    cout << "1. Passenger Management\n";
    cout << "2. Vehicle Management\n";
    cout << "3. Route Management\n";
    cout << "4. Booking Management\n";
    cout << "0. Exit\n";

    cout << "\nEnter your choice: ";

    int choice;
    cin >> choice;

    switch (choice)
    {
        case 1:
            cout << "Passenger Management Selected\n";
            break;

        case 2:
            cout << "Vehicle Management Selected\n";
            break;

        case 3:
            cout << "Route Management Selected\n";
            break;

        case 4:
            cout << "Booking Management Selected\n";
            break;

        case 0:
            cout << "Exiting System...\n";
            break;

        default:
            cout << "Invalid Choice!\n";
    }

    return 0;
}
