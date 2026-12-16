
#pragma once

#include <iostream>
#include <string>

#include "OutputFolder.h"

using namespace std;

enum class LaunchMode
{
    WindowWithConflictual,
    WindowWithoutConflictual,
    Test,
    Bench,
    Capture,
    CaptureMulti,
    Quit
};

class LaunchMenu
{
public:
    static LaunchMode Choose(const int _argc, char* _argv[], const string& _title)
    {
        if (_argc > 1)
        {
            return FromArgument(_argv[1]);
        }

        return Ask(_title);
    }

    static bool IsInteractive(const int _argc)
    {
        return _argc <= 1;
    }

    static void WaitForEnter()
    {
        cout << endl << "Appuyez sur Entree pour fermer..." << endl;
        string _line;
        getline(cin, _line);
    }

private:
    static LaunchMode FromArgument(const string& _argument)
    {
        if (_argument == "--test")
            return LaunchMode::Test;

        if (_argument == "--bench")
            return LaunchMode::Bench;

        if (_argument == "--capture")
            return LaunchMode::Capture;

        if (_argument == "--capture-multi")
            return LaunchMode::CaptureMulti;

        cout << "Argument inconnu : " << _argument
            << " (attendu : --test, --bench ou --capture)" << endl;

        return LaunchMode::Quit;
    }

    static string DigitsOnly(const string& _text)
    {
        string _digits;

        for (const char _character : _text)
        {
            if (_character >= '0' && _character <= '9')
                _digits += _character;
        }

        return _digits;
    }

    static void PrintMenu(const string& _title)
    {
        cout << "=== " << _title << " ===" << endl << endl
            << "  1. Lancer sans les Conflictual" << endl
            << "     Simulation classique, sans magnetisme ni combat." << endl << endl
            << "  2. Lancer avec les Conflictual" << endl
            << "     Simulation avec les deux particules speciales et le systeme de duel." << endl << endl 
            << "  3. Verifier le multithread" << endl
            << "     Compare les versions mono et multi et verifie leurs resultats." << endl << endl
            << "  4. Mesurer les performances" << endl
            << "     Mesure les performances avec 1, 2, 4 puis 8 threads." << endl << endl
            << "  5. Faire une capture d'ecran" << endl
            << "     Ouvre la fenetre quelques secondes et enregistre une image PNG." << endl << endl
            << "  0. Quitter" << endl << endl
            << "Les fichiers produits vont dans le dossier "
            << OutputFolder::name << " du projet." << endl
            << "Pour des mesures justes, lancez en Release." << endl << endl;
    }

    static LaunchMode Ask(const string& _title)
    {
        PrintMenu(_title);

        while (true)
        {
            cout << "Votre choix (0 a 5) : ";

            string _input;

            if (!getline(cin, _input))
                return LaunchMode::Quit;

            const string _line = DigitsOnly(_input);

            if (_line == "1")
                return LaunchMode::WindowWithoutConflictual;

            if (_line == "2")
                return LaunchMode::WindowWithConflictual;

            if (_line == "3")
                return LaunchMode::Test;

            if (_line == "4")
                return LaunchMode::Bench;

            if (_line == "5")
                return LaunchMode::Capture;

            if (_line == "0")
                return LaunchMode::Quit;

            cout << "Choix invalide : tapez un chiffre de 0 a 5, puis Entree." << endl;
        }
    }
};
