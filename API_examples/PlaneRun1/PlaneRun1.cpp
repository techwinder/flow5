
#include <iostream>
#include <filesystem>

#include <api.h>
#include <flow5-io.h>
#include <foil.h>
#include <objects2d.h>
#include <objects3d.h>
#include <panelanalysis.h>
#include <planepolar.h>
#include <planepolarnamemaker.h>
#include <planetask.h>
#include <planexfl.h>
#include <units.h>

#ifdef WIN32
    #include <Windows.h>
#endif




#if defined ACCELERATE_NEW_LAPACK
    #include <Accelerate/Accelerate.h>
    #define lapack_int int
#elif defined INTEL_MKL
    #include <mkl.h>
#elif defined OPENBLAS
    #include <openblas/cblas.h>
#endif

int main()
{
#ifdef WIN32
    // enable UTF8 characters
    SetConsoleOutputCP(65001);
#endif

    std::cout << std::endl << std::endl;

    printf("flow5 plane run\n");

    // Configure LAPACK
    std::string strange;

#ifdef OPENBLAS

    strange.clear();
    switch(openblas_get_parallel())
    {
        //        https://github.com/OpenMathLib/OpenBLAS/wiki/Faq/a15b786986841d2e4e4e84e3f2ecff9c3b263b32
        //openblas_get_parallel() will return 0 for a single-threaded library, 1 if multithreading without OpenMP, 2 if built with USE_OPENMP=1
        case 0:  strange = "OpenBlas: single-threaded library";     break;
        case 1:  strange = "OpenBlas: multi-threading without OMP"; break;
        case 2:  strange = "OpenBlas: built with USE_OPENMP=1";     break;
        default: strange = "openblas_get_parallel() return error";
    }
    std::cout << strange << std::endl << std::endl;

#elif defined INTEL_MKL

    strange.clear();
    int nt = mkl_get_max_threads();

    mkl_set_dynamic(0);

    if (1 == mkl_get_dynamic())
    {
        strange += "MKL dynamic threading is enabled\n";
        strange += std::format("Intel MKL may use less than {:d} threads for a large problem", nt);
    }
    else
    {
        strange += "MKL dynamic threading is disabled\n";
        strange += std::format("Intel MKL should use {:d} threads for a large problem", nt);
    }

    std::cout << strange << std::endl << std::endl;

#endif

    // [Optional: set user units] Used when importing or exporting data
    // Will be used here to the export polar in selected units
    // Select the custom units
    Units::setLengthUnit(Units::MM); // millimetres
    Units::setMassUnit(Units::G); // gram
    //  set conversion factors and update variable names
    globals::updateUnits();

    // Preload some project file
    /*
    std::string logload;
    std::string loadfilepath = "/path/to/file.fl5";
    if(!io::loadProject(loadfilepath, logload))
    {
        std::cerr << logload << std::endl;
    }
    */

    // Start by creating the foils needed to build the wings
    // flow5 objects, i.e. foils, planes, boats and their polar and opp children
    // should always be allocated on the heap

    Foil *pFoilN2413 = new Foil;
    if(!Objects2d::makeNacaFoil(pFoilN2413, 2413, 200))
    {
        // this should not happen
        std::cerr << "Error making foil NACA 2413" << std::endl;
        delete pFoilN2413;
        return 0;
    }
    pFoilN2413->setName("NACA 2413");
    Objects2d::insertThisFoil(pFoilN2413);

    Foil *pFoilN0009 = new Foil;
    if(!Objects2d::makeNacaFoil(pFoilN0009, 9, 200))
    {
        // this should not happen
        std::cerr << "Error making foil NACA 0009" << std::endl;
        delete pFoilN0009;
        delete pFoilN2413;
        return 0;
    }
    pFoilN0009->setName("NACA 0009");
    Objects2d::insertThisFoil(pFoilN0009);


    // set the style for these foils and their children objects, i.e. polars and operating points
    pFoilN0009->setTheStyle({true, Line::SOLID, 2, {31, 111, 231}, Line::NOSYMBOL});
    pFoilN2413->setTheStyle({true, Line::SOLID, 2, {231, 111, 31}, Line::NOSYMBOL});


    // repanel
    int  npanels = 150;
    double amp = 0.7; // 0.0: no bunching, 1.0: max. bunching
    pFoilN0009->rePanel(npanels, amp);
    pFoilN2413->rePanel(npanels, amp);

    // define the flaps
    pFoilN0009->setTEFlapData(true, 0.7, 0.5, 0.0); // stores the parameters
    pFoilN2413->setTEFlapData(true, 0.7, 0.5, 0.0); // stores the parameters


    // Could also read a foil from file
/*    Foil *pFoilClarkY = new Foil;
    std::string pathname = "/path/to/clarky.dat";
    int iLineError(-1);
    // readFoilFile() has been left in flow5-lib and not moved to flow5-io-lib
    // because it is of common use and requires only the STL and not QtCore
    bool bOK = objects::readFoilFile(pathname, pFoilClarkY, iLineError);

    if(bOK)
    {
        pFoilClarkY->setLineWidth(2);
        pFoilClarkY->setLineColor({255, 201, 51});
        Objects2d::insertThisFoil(pFoilClarkY);

        std::cout <<"The foil "<< pFoilClarkY-> name() <<" has been created and added to the database" << std::endl<< std::endl;
    }
    else
    {
        delete pFoilClarkY;
        std::cerr <<  "Error reading the file " << pathname << " at line " << iLineError << std::endl;
        Objects2d::deleteObjects();
        return 0;
    }*/


    // Create and define a new xfl-type plane
    PlaneXfl* pPlaneXfl = new PlaneXfl;
    {
        //Set the plane's name now to ensure the plane is inserted in alphabetical order
        pPlaneXfl->setName("The Plane!");

        // We insert the plane = store the pointer
        // This ensures that the heap memory will not be lost and will be released properly
        // This should be done after the plane has been given a name
        Objects3d::insertPlane(pPlaneXfl);

        // set the style for this plane's children objects, i.e. polars and operating points
        pPlaneXfl->setTheStyle({true, Line::SOLID, 2, {71, 171, 231}, Line::NOSYMBOL});

        // Build the default plane, i.e. the one displayed by default in the plane editor
        // pPlaneXfl->makeDefaultPlane();

        // Build from scratch
        WingXfl *pWing = pPlaneXfl->addWing();
        pWing->setName("Main wing"); // for user information only
        pWing->makeDefaultWing();

        pWing = pPlaneXfl->addWing();
        pWing->setName("Elevator");
        pWing->makeDefaultStab();

        pWing = pPlaneXfl->addWing();
        pWing->setName("Fin");
        pWing->makeDefaultFin();


        // Set the inertia properties
        // All units must be provided in I.S. standard, i.e. meters and kg
        Inertia &inertia = pPlaneXfl->inertia();
        {
            // Entering the masse in the custom unit, i.e. grams and millimeters
            // and using the conversion factors
            inertia.appendPointMass(300.0/Units::kgtoUnit(), {-350.0/Units::mtoUnit(),0,0},  "Nose lead");
            inertia.appendPointMass(200.0/Units::kgtoUnit(), {-250.0/Units::mtoUnit(),0,0},  "Battery and receiver");
            inertia.appendPointMass(100.0/Units::kgtoUnit(), { -50.0/Units::mtoUnit(),0,0},  "Two servos");
            inertia.appendPointMass(350.0/Units::kgtoUnit(), {-200.0/Units::mtoUnit(),0,0},  "Fuse fore");
            inertia.appendPointMass(500.0/Units::kgtoUnit(), { 300.0/Units::mtoUnit(),0,0},  "Fuse mid");
            inertia.appendPointMass(200.0/Units::kgtoUnit(), { 650.0/Units::mtoUnit(),0,0},  "Fuse aft");
        }

        // Define the main wing
        {
            // Get a reference to the main wing object for ease of access
            WingXfl &mainwing = *pPlaneXfl->mainWing(); // or pPlaneXfl->wing(0);
            mainwing.setColor({131, 177, 209});

            // Get a ref to the wing's inertia properties
            Inertia &inertia = mainwing.inertia();
            {
                inertia.setStructuralMass(0.55);
                inertia.appendPointMass({30.0/Units::kgtoUnit(), {130.0/Units::mtoUnit(),  150.0/Units::mtoUnit(), 30.0/Units::mtoUnit()}, "Right flap servo" });
                inertia.appendPointMass({30.0/Units::kgtoUnit(), {130.0/Units::mtoUnit(), -150.0/Units::mtoUnit(), 30.0/Units::mtoUnit()}, "Left flap servo" });
                inertia.appendPointMass({30.0/Units::kgtoUnit(), {130.0/Units::mtoUnit(),  950.0/Units::mtoUnit(), 80.0/Units::mtoUnit()}, "Right aileron servo" });
                inertia.appendPointMass({30.0/Units::kgtoUnit(), {130.0/Units::mtoUnit(), -950.0/Units::mtoUnit(), 80.0/Units::mtoUnit()}, "Left aileron servo" });
            }

            // position the main wing
            pPlaneXfl->setWingPosition(&mainwing, {0,0,0});
            // or
            // pPlaneXfl->setWingPosition(0, {0,0,0});  // mainwing was added first so index=0

            //insert a section between root and tip, i.e. between indexes 0 and 1
            mainwing.insertSection(1);

            // Edit the geometry
            // From now on, entering the values in IS units and degrees directly for simplicity.
            for(int isec=0; isec<mainwing.nSections(); isec++)
            {
                // Get a reference to the wing section for ease of access
                WingSection &sec = mainwing.section(isec);
                sec.setLeftFoilName(pFoilN2413->name());
                sec.setRightFoilName(pFoilN2413->name());
                // the number of chordwise panels - must be the same for all sections
                sec.setNX(13);
                // set a moderate panel concentration at LE and TE
                sec.setXDistType(xfl::TANH);
            }

            //root section
            WingSection &sec0 = mainwing.rootSection(); // or mainwing.section(0);
            {
                sec0.setDihedral(3.5); // degrees
                sec0.setChord(0.25);   // meters
                sec0.setNY(13);
                sec0.setYDistType(xfl::UNIFORM);
            }

            // mid section
            WingSection &sec1 = mainwing.section(1);
            {
                sec1.setXOffset(0.03);    // the offset in the X direction, meters
                sec1.setDihedral(7.5);    // degrees
                sec1.setYPosition(0.75);  // meters
                sec1.setChord(0.200);     // meters
                sec1.setTwist(-2.5);      // degrees
                sec1.setNY(19);
                sec1.setYDistType(xfl::INV_EXP); // moderate panel concentration at wing tip
            }

            // tip section
            WingSection &sec2 = mainwing.tipSection(); // or mainwing.section(2);
            {
                sec2.setYPosition(1.47); // meters
                sec2.setXOffset(0.065);  // the offset in the X direction, meters
                sec2.setChord(0.13);     // meters
                sec2.setTwist(-3.5);     // degrees
            }
        }

        // Define the elevator
        {
            WingXfl *pElev = pPlaneXfl->elevator(); // or pPlaneXfl->wing(1);
            pElev->setColor({73, 111, 157});

            // position the elevator
            // using the custom units i.e. mm with conversion factor
            pPlaneXfl->setWingPosition(pElev, {870.0/Units::mtoUnit(), 0.000, 210.0/Units::mtoUnit()});
            pPlaneXfl->setRyAngle(pElev, -2.5);

            // define the inertia
            Inertia &inertia = pElev->inertia();
            inertia.setStructuralMass(0.05);

            // define the geometry
            for(int isec=0; isec<pElev->nSections(); isec++)
            {
                // Get a reference to the wing section for ease of access
                WingSection &sec = pElev->section(isec);
                sec.setLeftFoilName(pFoilN0009->name());
                sec.setRightFoilName(pFoilN0009->name());
                // the number of chordwise panels - must be the same for all sections
                sec.setNX(7); // prime numbers are perfect by nature
                // set a moderate panel concentration at LE and TE
                sec.setXDistType(xfl::TANH);
            }
            pElev->rootSection().setChord(0.13);
            pElev->tipSection().setXOffset(0.01);
            pElev->tipSection().setYPosition(0.247);
        }

        // Define the Fin
        {
            // get a convenience reference or a pointer for ease of access
            WingXfl &fin = *pPlaneXfl->fin();
            // or  WingXfl *pFin = pPlaneXfl->fin(); // or WingXfl *pFin = pPlaneXfl->wing(2);

            fin.setColor({79, 79, 191});
            fin.inertia().setStructuralMass(0.035);

            // position the fin
            // using the custom units i.e. mm with conversion factor
            pPlaneXfl->setWingPosition(&fin, {830.0/Units::mtoUnit(), 0.000, 10.0/Units::mtoUnit()});
            pPlaneXfl->setRxAngle(&fin, -90.0);

            // Make double sure that the fin is closed on its inner section
            // since it is NOT connected to a fuselage
            fin.setClosedInnerSide(true);

            for(int isec=0; isec<fin.nSections(); isec++)
            {
                WingSection &sec = fin.section(isec);
                sec.setLeftFoilName(pFoilN0009->name());
                sec.setRightFoilName(pFoilN0009->name());
                sec.setNX(7); // prime numbers are perfect by nature
                sec.setXDistType(xfl::TANH);
            }

            WingSection &rootsection = fin.rootSection();
            {
                rootsection.setChord(0.19);
            }

            WingSection &tipsection = fin.tipSection();
            {
                tipsection.setYPosition(0.17);
                tipsection.setChord(0.09);
            }
        }

        // Assemble the plane and build the triangular mesh
        bool bThickSurfaces = false;
        bool bIgnoreFusePanels = false; // unused in the present case
        bool bMakeTriMesh = true;
        pPlaneXfl->makePlane(bThickSurfaces, bIgnoreFusePanels, bMakeTriMesh);
    }

    // Define an analysis
    PlanePolar *pPlPolar = new PlanePolar;
    {
        // give the polar a temporary name
        //        pPlPolar->setName("a T2 polar");

        pPlPolar->setTheStyle({true, Line::SOLID, 2, {239, 51, 153}, Line::NOSYMBOL});

        // attach the polar to the plane
        pPlPolar->setPlaneName(pPlaneXfl->name());
        // define the properties
        pPlPolar->setType(xfl::T2POLAR);
        pPlPolar->setAnalysisMethod(xfl::TRIUNIFORM);
        pPlPolar->setReferenceDim(xfl::PROJECTED);

        pPlPolar->setReferenceArea(pPlaneXfl->projectedArea());
        pPlPolar->setReferenceSpanLength(pPlaneXfl->projectedSpan());
        pPlPolar->setReferenceChordLength(pPlaneXfl->mac());

        pPlPolar->setThinSurfaces(true);
        pPlPolar->setViscous(true);
        pPlPolar->setViscOnTheFly(true);
        pPlPolar->setTransAtHinge(true);

        // [Optional]: define flap settings
        // This polar will simulate a flap down configuration
        // Resize the number of ctrls to match the number of wings
        pPlPolar->resizeFlapCtrls(pPlaneXfl);
        {
            // sanity check: the number of ctrls is the same as the number of wings
            assert(pPlPolar->nFlapCtrls()==pPlaneXfl->nWings()); // since all the wings are flapped

            // give the control a name
            pPlPolar->setFlapCtrlsName("Flaps down");

            // get a reference to the main wing's flap controls
            AngleControl &mainwingctrls = pPlPolar->flapCtrls(0);
            {
                // get a reference to the main wing
                WingXfl &mainwing = *pPlaneXfl->wing(0);
                // sanity check: the number of flap deflections should be the same
                // as the main wing's number of flaps, i.e. 4
                assert(mainwingctrls.nValues()==mainwing.nFlaps());

                // Flaps are numbered from left to right
                // Set their deflection, + is down, unit is degrees
                // Note: arrays in C are indexed starting at 0
                mainwingctrls.setValue(0, +5);
                mainwingctrls.setValue(1, +5);
                mainwingctrls.setValue(2, +5);
                mainwingctrls.setValue(3, +5);
            }

            // get a reference to the elevator's flap controls
            AngleControl &elevctrls = pPlPolar->flapCtrls(1);
            {
                // the elevator's has been defined with two flaps
                elevctrls.setValue(0, +3);
                elevctrls.setValue(1, +3);
            }

            // the fin's flap is left to its default value = 0°
        }

        // leave the rest of the fields to their default values

        // Now that the polar's parameters have been defined,
        // it is possible to use flow5's default name maker
        PlanePolarNameMaker maker;
        std::string polarname = PlanePolarNameMaker::makeName(pPlaneXfl, pPlPolar);
        pPlPolar->setName(polarname);

        // Store the pointer to ensure that the object is not lost
        // This should be done after the polar has been given a name
        // since objects are referenced by their name and are stored
        // in alphabetical order
        Objects3d::insertPlPolar(pPlPolar);
    }

    // Define and run the analysis
    PlaneTask *pPlaneTask = new PlaneTask;
    {
        PanelAnalysis::setMaxThreadCount(16); // 1 by default

        pPlaneTask->outputToStdIO(true);
        pPlaneTask->setKeepOpps(true);

        pPlaneTask->setObjects(pPlaneXfl, pPlPolar);
        pPlaneTask->setComputeDerivatives(false);

        // Create a vector of operating point parameters to calculate
        // Unlike in the foil case, the order of calculation is unimportant,
        // so there is no needed for ranges; an unordered list is what is needed
        std::vector<double> opplist;
        double oppmin = -5.0; // start at -5°
        double oppmax = 11.0; // +11°
        double inc = 1.0; // (°)
        double opp = oppmin;
        int i=1;
        do
        {
            opplist.push_back(opp);
            opp = oppmin + double(i++)*inc;
        }
        while(opp<oppmax);

        pPlaneTask->setOppList(opplist);


        // we are running the task in this thread, so there's
        // no stopping it once it's launched,
        pPlaneTask->run();

        // Results are automatically stored in the polar and
        // in the planeOpp array, so no action needed


        // print the results
        printf("Created %d plane operating points\n\n", int(pPlaneTask->planeOppList().size()));

        std::string separator = ", ";
        // The results are exported using the custom unit labels and conversion factors
        std::string exportstr = pPlPolar->exportToString(separator);
        std::cout<<exportstr.c_str()<<std::endl;
        printf("\n");

        // clean up
        delete pPlaneTask;
    }

    // save the project; requires link to flow5-io-lib
    std::string logmsg;
    std::string projectfilepath;
    projectfilepath  = std::filesystem::temp_directory_path().string();
    projectfilepath += std::filesystem::path::preferred_separator;
    projectfilepath += "PlaneRun1.fl5";

    if(!io::saveProject(projectfilepath, logmsg))
    {
        // error saving
        std::cerr << logmsg << std::endl << std::endl;
    }
    else
    {
        std::cout << "Successfully saved the project file to " << projectfilepath << std::endl << std::endl;
    }

    // Must call! will delete the planes, foils and children objects
    // Memory leak otherwise
    globals::deleteObjects();

    std::cout << "done" << std::endl;

    return 0;

}






