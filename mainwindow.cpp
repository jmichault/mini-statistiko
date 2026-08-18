#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "eval.h"

#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QGraphicsTextItem>

#define MAXVAR 100
#define MinP 0.020
#define MaxP 0.980

// degré maximum du polynôme
#define MAXPOLY 15

bool
  TVarIsNum[MAXVAR] // la variable est-elle numérique ?
 ,Donnees=false;

int
  NbVar
 ;
long
  LCount// nombre de lignes dans les données
 ,LPoints// nombre de points utilisés
 ;

mpfr_t
  TmpSommes[MAXVAR]// somme des x
 ,TmpCarres[MAXVAR]// somme des x*x
 ,TmpEcart[MAXVAR] // ecart-type de x
 ,TmpVar[MAXVAR]
 ,TmpPdt[MAXVAR][MAXVAR] // somme des x*y
 ,TmpMat[MAXPOLY][MAXPOLY+1]
;

QString
  AsNomsVar[MAXVAR]
 ,AsDescVar[MAXVAR]
 ;
//int NbHeader=0; // nombre de lignes d'en-têtes

int DerPoly;

/******************* *
 TmpMat:array[0..MAXPOLY,0..MAXPOLY+1]of extended;
  lfPoly:array[0..MAXPOLY]of extended;
 lfX0,lfX1,lfY0,lfY1:extended;
 Precisionx:integer;//nb de points sur la courbe moyenne
 MinEchX:integer;// nb min de valeurs pour unpoint pour l'afficher
 Ficin:Textfile;
TmpSomme,TmpCompte,TmpCarre:array[0..PRECISIONXMax] of extended;
TmpA     // coefficients A des plans (Z = a.X + b.Y + c)
  ,TmpB  // coefficients B des plans
  ,TmpC  // coefficients C des plans
  ,TmpS  // somme des Z
  ,TmpSC // sommes des Z*Z
  ,TmpP  // somme des Z*variable
  ,TmpS2 // somme des (Z-variable)
  ,TmpSC2// somme des (Z-variable)*(Z-variable)
 :array[0..MAXVAR*MAXVAR] of extended;
 Tix     // indice variable x
 ,Tiy    // indice variable y
 :array[0..MAXVAR*MAXVAR] of integer;
 *********** */

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->tabWidget->setTabEnabled(0,true);
    ui->tabWidget->setTabEnabled(1,false);
    ui->tabWidget->setTabEnabled(2,false);
    ui->tabWidget->setTabEnabled(3,false);
  for (int i=0 ; i<MAXVAR ; i++)
  {
    mpfr_init2 (TmpSommes[i], PREC);
    mpfr_init2 (TmpCarres[i], PREC);
    mpfr_init2 (TmpEcart[i], PREC);
    mpfr_init2 (TmpVar[i], PREC);
    for (int j=0 ; j<MAXVAR ; j++)
      mpfr_init2 (TmpPdt[i][j], PREC);
  }
  for (int i=0 ; i<MAXPOLY ; i++)
    for (int j=0 ; j<=MAXPOLY ; j++)
      mpfr_init2 (TmpMat[i][j], PREC);

}


// lit les noms des variables dans l'en-tête de l'onglet données.
void MainWindow::litNomsVar()
{
 int i;
  LCount=0;
  if (Donnees)
  {
    NbVar=ui->TV_Datoj->model()->columnCount();
    for (i=0 ; i<NbVar ; i++)
    {
      AsNomsVar[i]=ui->TV_Datoj->model()->headerData(i,Qt::Horizontal,Qt::DisplayRole).toString();
    }
  }
/*
  else
  {
    nbvar:=MAXVAR-1;
    assignfile(ficin,EFichier.text);
    reset(ficin);
    case RGEntete.itemindex of
     1:
      begin
       LitEnteteTxt(ficin,asNomsVar,nbvar);
       for i:=1 to nbvar do
        asDescVar[i]:=asnomsvar[i];
      end;
     2:
      begin
       LitEnteteTxt(ficin,asDescVar,nbvar);
       LitEnteteTxt(ficin,asNomsVar,nbvar);
      end;
     else
       for i:=1 to MAXVAR do
        begin
         asnomsVar[i]:=intTostr(i);
         asDescVar[i]:=asnomsvar[i];
        end;
     end;
  }
***********************/
}

// lit une ligne de données dans TV_Datoj
void MainWindow::litVar(int ligne)
{
 long i;
  mpfr_set_d(TmpVar[0],1.0,MPFR_RNDD);
  if (Donnees)
  {
    for (i=0 ; i<ModelDatoj.columnCount() ; i++)
    {
      if (TVarIsNum[i])
      {
        QModelIndex idx = (ui->TV_Datoj->model()->index(ligne,i));
        bool doubleOk;
        double tmpLf = ui->TV_Datoj->model()->data(idx).toDouble(&doubleOk);
        if (!doubleOk)
          TVarIsNum[i]=false;
	else 
          mpfr_set_d(TmpVar[i], tmpLf, MPFR_RNDD);
      }
    }
  }
  //else litLigneTxt(ficin,TVarIsNum,TmpVar,nbVar);
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::on_Butono_sxargi_clicked()
{
  ModelDatoj.setNbHeader(0);
  for (int i=0 ; i<MAXVAR ; i++)
    TVarIsNum[i] = true;// au départ on suppose que toutes les variables sont numériques

  QString fileName = QFileDialog::getOpenFileName(this, ("Open File"), ".", ("Fichier Texte(*.csv *.txt)"));
  if (!fileName.isEmpty()) {
        if (ui->CB_Apartigilo->currentText() == "")
        {
          QString extension = QFileInfo(QFile(fileName)).completeSuffix();
          if (extension.toLower() == "csv" || extension.toLower() == "tsv") //known file extensions
            ModelDatoj.loadFromFile(fileName,';');
          else {
            while (true) {
                bool ok;
                QString s = QInputDialog::getText(this, tr("Unknown File Format"),
                                                  tr("Enter Delimiter:"), QLineEdit::Normal,
                                                  "", &ok);
                if (ok && s.size() == 1) {
                    QChar delim = s.constData()[0];
                    ModelDatoj.loadFromFile(fileName, delim);
                    break;
                }
            }
          }
        }
        else if (ui->CB_Apartigilo->currentText() == "\\t")
          ModelDatoj.loadFromFile(fileName,'\t');
        else  ModelDatoj.loadFromFile(fileName,ui->CB_Apartigilo->currentText()[0]);
        ui->TV_Datoj->setModel(&ModelDatoj);
        Donnees = true;
  }
  ui->Butono_Kor->setEnabled(true);
  ui->tabWidget->setTabEnabled(1,true);
  ui->tabWidget->setTabEnabled(2,false);
  ui->tabWidget->setTabEnabled(3,false);
  ModelDatoj.setNbHeader(ui->CB_kapo->currentIndex());
}

void MainWindow::on_Butono_Kor_clicked()
{
 int i,j;
 mpfr_t lfTmp , lfTmp2 ;
  mpfr_inits2 (PREC , lfTmp , lfTmp2 , (mpfr_ptr)NULL );
  for (i=0 ; i<MAXVAR ; i++)
  {
    TVarIsNum[i] = true;// au départ on suppose que toutes les variables sont numériques
    mpfr_set_d(TmpSommes[i],0.0,MPFR_RNDD); // somme des x
    mpfr_set_d(TmpCarres[i],0.0,MPFR_RNDD); // somme des x*x
    mpfr_set_d(TmpEcart[i],0.0,MPFR_RNDD);  // ecart-type de x
    for (j=0 ; j<MAXVAR ; j++)
      mpfr_set_d(TmpPdt[i][j],0.0,MPFR_RNDD);
  }
  litNomsVar();
  // boucle de lecture de la tableview :
  LCount = 0;
  LPoints = 0;
  mpfr_t Lfx[MAXVAR];
  for (j=0 ; j<NbVar ; j++)
  {
    mpfr_init2 (Lfx[j], PREC);
  }
  while (LCount < ui->TV_Datoj->model()->rowCount())
  {
    if (ui->CBGroupe->isChecked() )
    {
      for (j=0 ; j<NbVar ; j++)
      {
        mpfr_set_d(Lfx[j],0.0,MPFR_RNDD);
      }
      for (i=0 ; i< ui->SBGroupe->value() ; i++)
      {
        if (LCount <ui->TV_Datoj->model()->rowCount())
        {
          litVar(LCount);
          for (j=0 ; j<NbVar ; j++)
          {
            mpfr_add (Lfx[j] ,Lfx[j],TmpVar[j],MPFR_RNDD);
          }
          LCount++;
        }
        else
         break;
      }
      if (i< ui->SBGroupe->value())
       break;
      LPoints++;
      for (j=0 ; j<NbVar ; j++)
      {
        mpfr_div_si (TmpVar[j] ,Lfx[j],ui->SBGroupe->value(),MPFR_RNDD);
      }
    }
    else
    {
      litVar(LCount);
      LCount++;
      LPoints++;
    }
    for (i=0 ; i< NbVar ; i++)
    {
      mpfr_add ( TmpSommes[i] , TmpSommes[i] , TmpVar[i] , MPFR_RNDD);
      mpfr_sqr ( lfTmp , TmpVar[i] , MPFR_RNDD);
      mpfr_add ( TmpCarres[i] , TmpCarres[i] , lfTmp , MPFR_RNDD);
      for ( j=0 ; j< NbVar ; j++)
       if(TVarIsNum[i] && TVarIsNum[j])
        {
          mpfr_mul ( lfTmp , TmpVar[i] , TmpVar[j] , MPFR_RNDD);
          mpfr_add ( TmpPdt[i][j] , TmpPdt[i][j] , lfTmp , MPFR_RNDD);
	}
    }
  }
  // if not donnees then closefile(FicIn);
  ui->TW_Cor->setRowCount(NbVar);
  ui->TW_Cor->setColumnCount(NbVar);
  QStringList *VLabels=new QStringList();
  QStringList *HLabels=new QStringList();
  for (i=0 ; i< NbVar ; i++)
  {
    if(TVarIsNum[i])
    {
      //  lfTmp=(TmpCarres[i]/LPoints-TmpSommes[i]*TmpSommes[i]/LPoints/LPoints);
      mpfr_sqr ( lfTmp , TmpSommes[i] , MPFR_RNDD);
      mpfr_div_si (lfTmp , lfTmp , LPoints*LPoints ,MPFR_RNDD);
      mpfr_div_si (lfTmp2 , TmpCarres[i] , LPoints ,MPFR_RNDD);
      mpfr_sub ( lfTmp , lfTmp2 , lfTmp , MPFR_RNDD);
      
      // if (lfTmp >0) TmpEcart[i]=sqrt(lfTmp);
      if ( mpfr_sgn(lfTmp) >0 )
      {
        mpfr_sqrt ( TmpEcart[i] , lfTmp , MPFR_RNDD);
      }
       //else TmpEcart[i]=0;
      else
      {
	mpfr_set_ui ( TmpEcart[i] , 0 , MPFR_RNDD);
      }
       ui->TW_Cor->setColumnWidth(i+1,70);
    }
    else
    {
      ui->TW_Cor->setColumnWidth(i,2);
      ui->TW_Cor->setRowHeight(i,2);
    }
    if (ui->CB_kapo->currentIndex() ==1 )
      VLabels->append(QString("%1 : %2").arg(i+1).arg(AsNomsVar[i]));
    else if (ui->CB_kapo->currentIndex() ==2 )
      VLabels->append(QString("%1 : %2 : %3").arg(i+1).arg(AsNomsVar[i]).arg(AsDescVar[i]));
    else
      VLabels->append(QString("%1").arg(i+1));
    if (i==0)
    {
      long double somme,ecart;
      somme = mpfr_get_ld(TmpSommes[i],MPFR_RNDD)/LPoints;
      ecart = mpfr_get_ld(TmpEcart[i],MPFR_RNDD);
      HLabels->append(QString("N°:      %1\nmoyenne :  %2\nécart type : %3").arg(i+1).arg(somme,0,'g',3).arg(ecart,0,'g',3));
    }
    else
    {
      long double somme,ecart;
      somme = mpfr_get_ld(TmpSommes[i],MPFR_RNDD)/LPoints;
      ecart = mpfr_get_ld(TmpEcart[i],MPFR_RNDD);
      HLabels->append(QString("%1\n%2\n%3").arg(i+1).arg(somme,0,'g',3).arg(ecart,0,'g',3));
    }
  }
  ui->TW_Cor->setVerticalHeaderLabels(*VLabels);
  ui->TW_Cor->setHorizontalHeaderLabels(*HLabels);

  for (i=0 ; i<NbVar ; i++)
  {
    if(! TVarIsNum[i]) continue;
    for ( j=0 ; j< NbVar ; j++)
    {
      if(TVarIsNum[j])
      {
         //lfTmp=TmpPdt[i][j]/LPoints-TmpSommes[i]*TmpSommes[j]/LPoints/LPoints;
         mpfr_mul ( lfTmp , TmpSommes[i], TmpSommes[j] , MPFR_RNDD);
         mpfr_div_si (lfTmp , lfTmp , LPoints*LPoints ,MPFR_RNDD);
         mpfr_div_si (lfTmp2 , TmpPdt[i][j] , LPoints ,MPFR_RNDD);
         mpfr_sub ( lfTmp , lfTmp2 , lfTmp , MPFR_RNDD);
         if ( (mpfr_sgn(TmpEcart[i]) != 0) && (mpfr_sgn(TmpEcart[j]) != 0))
	 {
            mpfr_div ( lfTmp , lfTmp, TmpEcart[i] , MPFR_RNDD);
            mpfr_div ( lfTmp , lfTmp, TmpEcart[j] , MPFR_RNDD);
	 }
         else mpfr_set_ui(lfTmp,0, MPFR_RNDD);
	 long double lfVal = mpfr_get_ld(lfTmp,MPFR_RNDD);
         QTableWidgetItem *item=new QTableWidgetItem(QString("%1").arg(lfVal,0,'g',3));
         //int brillance=trunc(abs(lfTmp*127));
         //item->setBackground(QColor(100+brillance/2,100+brillance,100+brillance/2));
         //item->setForeground(QColor(128+brillance,128+brillance,128+brillance));

         if(mpfr_cmp_d(lfTmp,0.9)>0 || mpfr_cmp_d(lfTmp,-0.9)<0)
           item->setForeground(Qt::red);
         else if(mpfr_cmp_d(lfTmp,0.5)>0 || mpfr_cmp_d(lfTmp,-0.5)<0)
           item->setForeground(Qt::magenta);
         else if(mpfr_cmp_d(lfTmp,0.3)>0 || mpfr_cmp_d(lfTmp,-0.3)<0)
           item->setForeground(Qt::darkMagenta);
         else
           item->setForeground(Qt::gray);

         ui->TW_Cor->setItem(j,i,item);
         //ui->TW_Cor->setItem(j,i,new QTableWidgetItem(QString("%1").arg(lfTmp,0,'g',3)));
      }
    }
  }
  ui->tabWidget->setTabEnabled(0,true);
  ui->tabWidget->setTabEnabled(1,true);
  ui->tabWidget->setTabEnabled(2,true);
  ui->tabWidget->setTabEnabled(3,true);
  mpfr_clears (lfTmp , lfTmp2 , (mpfr_ptr)NULL );
  for (j=0 ; j<NbVar ; j++)
  {
    mpfr_clear (Lfx[j]);
  }
}

void afficheMatrice(int n)
{
  for ( int i=0 ; i<=n ; i++)
  {
    for ( int j=0 ; j<=n+1 ; j++)
    {
      printf(" %5.3Lf ",mpfr_get_ld(TmpMat[i][j],MPFR_RNDD));
    }
    printf("\n");
  }
}

/**********************
 * résout le système de (n+1) équations à (n+1) inconnues contenu dans TmpMat.
 *  equation i :  somme(0<=j<=n) des ( Xj * TmpMat[i][j] ) + TmpMat[i][n+1] = 0
 * TmpMat est donc un tableau de (n+1) lignes * (n+2) colonnes.
*************************/
void resoutMatrice(int n)
{
 int i,i2,j;
 mpfr_t lfTmp;
 mpfr_init2(lfTmp , PREC);
  printf("matrice à résoudre :\n");
  afficheMatrice(n);
  for (i=0 ; i<=n ; i++)
  {
    //ramener le coefficient de la ieme inconnue à 1 :
    mpfr_set ( lfTmp , TmpMat[i][i] , MPFR_RNDD);
    //TODO gérer le cas TmpMat[i][i] == 0.0 ...
    //
    for ( j=0 ; j<=n+1 ; j++)
       if (mpfr_sgn(lfTmp) !=0)
	 mpfr_div(TmpMat[i][j] , TmpMat[i][j] , lfTmp, MPFR_RNDD);
    // on a donc Xi = - (somme des (Xj * TmpMat[i][j] ) -TmpMat[i][n] .
    // on remplace Xi par sa valeur dans les équations suivantes :
    for ( i2=i+1 ; i2<=n ; i2++)
    {
      for ( j=i+1 ; j<=n+1 ; j++)
      {
	  mpfr_mul(lfTmp , TmpMat[i][j],TmpMat[i2][i] , MPFR_RNDD);
	  mpfr_sub(TmpMat[i2][j] , TmpMat[i2][j] , lfTmp , MPFR_RNDD);
      }
      mpfr_set_si(TmpMat[i2][i] , 0 , MPFR_RNDD);
    }
  }
  printf("matrice simplifiée :\n");
  afficheMatrice(n);
  // on obtient ainsi la valeur de Xn dans -TmpMat[n][n+1], on répercute sa valeur
  // dans les équations précédentes, ce qui nous donne Xn-1, ... :
  for (i=n ; i>=1 ; i--)
  {
    // remplacer la ieme inconnue par sa valeur
    // dans les équations précédentes :
    for ( i2=i-1 ; i2>=0 ; i2--)
    {
	mpfr_mul(lfTmp ,  TmpMat[i][n+1] , TmpMat[i2][i] , MPFR_RNDD);
	mpfr_sub(TmpMat[i2][n+1] , TmpMat[i2][n+1] , lfTmp , MPFR_RNDD);
        mpfr_set_si( TmpMat[i2][i] , 0 , MPFR_RNDD);
    }
  }
  printf("matrice résolue :\n");
  afficheMatrice(n);
   // normalement, on obtient une matrice carrée diagonale unitaire + les solutions dans la dernière colonne
  mpfr_clear(lfTmp);
}

int getvars(QString x)
{
  for ( int i=0 ; i<NbVar ; i++ )
  {
    QString var=AsNomsVar[i];
    var.replace(' ','_');
    if (x==var)
        return i+1;
  }
  return -1;
}

mpfr_ptr getvari(int x)
{
  return TmpVar[x-1];
}

//Régression linéaire multiple :
// on utilise la méthode des moindres carrés «ordinaire» (i.e. sur l'ordonnée= en vertical)
// avec n variables (V0 à Vn-1) :
// droite cherchée : f(x) = A0 * V0 + A1 * V1 ....+ An-1 * Vn-1 + An
// somme des carrés = somme( (Y-f(x)) * (Y-f(x)) )
//                  = somme ( (Y - A0*V0 -A1*V1... -An ) * (Y - A0*V0 -A1*V1... -An ) )
//                  = somme ( Y*Y) + Ai*Ai*somme(Vi*Vi) + An*An*somme(1)
//                      + 2*Ai*Aj*somme[(Vi*Vj)]...(pour j de 0 à n-1 avec j!=i)
//                      - 2*Ai*somme(Y*Vi)
//                      + 2*An*Ai*somme(Vi)
//                      - 2*An*somme(Y)
//
// le moindre carré est obtenu quand toutes les dérivées s'annulent :
//      pour tout i : d S/ d Ai = 0
//      pour i<n : d S / d Ai = d AiCarré*somme(ViCarré) + 2*Ai*Aj*somme (Vi*Vj)pour(j!=i) -2*Ai*somme(Y*Vi)
//                                +  2*An*Ai*somme(Vi)/ d Ai
//              = 2*Ai*somme(Vi*Vi) +2*Aj*somme(Vj*Vi) -2*somme(Y*Vi) +2*An*somme(Vi)
//              -->       Ai*somme(Vi*Vi)
//                        + Aj*somme(Vj*Vi)...(pour tout j de 0 à n-1 avec j!=i)
//                        + An*somme(Vi)
//                        - somme(Y*Vi)
//                                = 0
//      pour i=n : d S / d An = 2*An*somme(1)
//                                + 2*Ai*somme(Vi)...(pour i de 0 à n-1)
//                                - 2*somme(Y)
//              -->     Ai*somme(Vi) + An*somme(1) - somme(Y) = 0
//
//
// tVars = tableau des variables
// nbvars = nb de variables
// ligne = numéro de ligne dans la QTableWidget
void MainWindow::RegLin(int *tVars, int nbvars, int ligne)
{
 int varY;// numéro de la variable à expliquer
 QString formule,tmpstr;
 mpfr_t lfTmp, lfTmp2, constante, moy;
  mpfr_inits2 ( PREC , lfTmp, lfTmp2, constante, moy , (mpfr_ptr)NULL );
  varY=ui->SB_Reg_V0->value()-1;
    // remplir la matrice des équations à résoudre
    for (int i=0 ; i<nbvars ; i++)
    {
      for (int j=0 ; j<nbvars ; j++)
        mpfr_div_si( TmpMat[i][j] , TmpPdt[tVars[i]][tVars[j]] , LPoints , MPFR_RNDD);
      mpfr_div_si( TmpMat[i][nbvars] , TmpSommes[tVars[i]] , LPoints , MPFR_RNDD);
      mpfr_div_si( lfTmp , TmpPdt[tVars[i]][varY] , LPoints , MPFR_RNDD);
      mpfr_neg (  TmpMat[i][nbvars+1] , lfTmp , MPFR_RNDD);
    }
    for (int j=0 ; j<nbvars ; j++)
      mpfr_set ( TmpMat[nbvars][j] , TmpSommes[tVars[j]], MPFR_RNDD);
    mpfr_set_si ( TmpMat[nbvars][nbvars] , LPoints, MPFR_RNDD);
    mpfr_neg ( TmpMat[nbvars][nbvars+1] , TmpSommes[varY] , MPFR_RNDD);
    // résoudre la matrice
    resoutMatrice(nbvars);
    //afficher la liste des variables
    formule="";
    for (int i=0 ; i<nbvars ; i++)
    {
      formule.append(QString("-%1").arg(tVars[i]+1));
      ModelRegLin.setData(ligne,4+i,QString("%1").arg(tVars[i]+1));
      //ui->TV_RegLin->setItem(ligne,4+i,new QTableWidgetItem(QString("%1").arg(tVars[i]+1)));
    }
    ModelRegLin.setData(ligne,0,formule);
    //
    // afficher le polynôme
    formule="";
    if (ui->CBUzuMoy->isChecked())
    {
      mpfr_set_si( constante , 0 , MPFR_RNDD );
      mpfr_sub (constante , constante , TmpMat[nbvars][nbvars+1] , MPFR_RNDD );
      if (ui->CBNomoj->isChecked())
      {
        for (int j=0 ; j<nbvars ; j++)
        {
          QString Nomo=ModelDatoj.header1[tVars[j]];
          Nomo.replace(' ','_');
          mpfr_div_si (moy , TmpSommes[tVars[j]] , LPoints , MPFR_RNDD );
	  mpfr_mul ( lfTmp , moy , TmpMat[j][nbvars+1] , MPFR_RNDD );
	  mpfr_sub ( constante , constante , lfTmp , MPFR_RNDD );
	  long double ldTmp = mpfr_get_ld(TmpMat[j][nbvars+1] , MPFR_RNDD );
	  long double ldMoy = mpfr_get_ld(moy , MPFR_RNDD );
          if (mpfr_sgn(moy)>=0)
            formule.append(QString("(%1-%2)*%3+").arg(Nomo).arg(ldMoy,0,'G',4).arg(-ldTmp,0,'G',4));
          else
            formule.append(QString("(%1+%2)*%3+").arg(Nomo).arg(-ldMoy,0,'G',4).arg(-ldTmp,0,'G',4));
        }
        if(mpfr_sgn(constante) <0)
            formule.truncate(formule.length()-1);
        formule.append(QString("%1").arg(mpfr_get_ld(constante, MPFR_RNDD ) ,0,'G',4));
      }
      else
      {
        for (int j=0 ; j<nbvars ; j++)
        {
          mpfr_div_si (moy , TmpSommes[tVars[j]] , LPoints , MPFR_RNDD );
	  mpfr_mul ( lfTmp , moy , TmpMat[j][nbvars+1] , MPFR_RNDD );
	  mpfr_sub ( constante , constante , lfTmp , MPFR_RNDD );
          if (mpfr_sgn(moy)>=0)
            formule.append(QString("(:%1-%2)*%3+").arg(tVars[j]+1).arg(mpfr_get_ld(moy, MPFR_RNDD ) ,0,'G',4).arg(-mpfr_get_ld(TmpMat[j][nbvars+1], MPFR_RNDD ) ,0,'G',4));
          else
            formule.append(QString("(:%1+%2)*%3+").arg(tVars[j]+1).arg(-mpfr_get_ld(moy, MPFR_RNDD ) ,0,'G',4).arg(-mpfr_get_ld(TmpMat[j][nbvars+1], MPFR_RNDD ) ,0,'G',4));
        }
        formule.append(QString("%1").arg(mpfr_get_ld(constante, MPFR_RNDD ) ,0,'G',4));
      }

    }
    else
    {
      formule=QString("%1").arg(-mpfr_get_ld(TmpMat[nbvars][nbvars+1], MPFR_RNDD ) );
      if (ui->CBNomoj->isChecked())
      {
        for (int j=0 ; j<nbvars ; j++)
        {
          QString Nomo=ModelDatoj.header1[tVars[j]];
          Nomo.replace(' ','_');
          formule.append(QString("+%1*%2").arg(Nomo).arg(-mpfr_get_ld(TmpMat[j][nbvars+1], MPFR_RNDD ) ,0,'G',4));
        }
      }
      else
      {
        for (int j=0 ; j<nbvars ; j++)
          formule.append(QString("+:%1*%2").arg(tVars[j]+1).arg(-mpfr_get_ld(TmpMat[j][nbvars+1], MPFR_RNDD ) ,0,'G',4));
      }
    }
    ModelRegLin.setData(ligne,1,formule);
    //calcul moyenne et écart type
    mpfr_t lfS,lfSC,lfS2,lfSC2,lfP,lfZ,lfEcart,lfY;
    mpfr_inits2( PREC , lfS,lfSC,lfS2,lfSC2,lfP,lfZ,lfEcart,lfY, (mpfr_ptr)NULL);
    mpfr_set_si(lfS,0,MPFR_RNDD);
    mpfr_set_si(lfSC,0,MPFR_RNDD);
    mpfr_set_si(lfS2,0,MPFR_RNDD);
    mpfr_set_si(lfSC2,0,MPFR_RNDD);
    mpfr_set_si(lfP,0,MPFR_RNDD);
    formule = ModelRegLin.data(ligne,1).toString();
    QList<struct TTok> evalTokens;
    evalExpr(formule,getvars,&evalTokens);
    for(int ligneEnCours=0 ; ligneEnCours < ui->TV_Datoj->model()->rowCount() ; ligneEnCours++ )
    {
      if (ui->CBGroupe->isChecked() )
      {
        mpfr_set_si(lfZ,0,MPFR_RNDD);
        mpfr_set_si(lfY,0,MPFR_RNDD);
        int i;
        for (i=0 ; i< ui->SBGroupe->value() ; i++)
        {
          if (ligneEnCours < ui->TV_Datoj->model()->rowCount())
          {
            litVar(ligneEnCours);
            mpfr_add (lfZ , lfZ , evalTok(getvari,&evalTokens),MPFR_RNDD);
            mpfr_add (lfY , lfY , TmpVar[varY],MPFR_RNDD);
            ligneEnCours++;
          }
          else
           break;
        }
        if (i< ui->SBGroupe->value())
          break;
        mpfr_div_si (lfZ , lfZ , ui->SBGroupe->value(),MPFR_RNDD);
        mpfr_div_si (lfY , lfY , ui->SBGroupe->value(),MPFR_RNDD);
      }
      else
      {
        litVar(ligneEnCours);
        mpfr_set ( lfZ , evalTok(getvari,&evalTokens),MPFR_RNDD);
        mpfr_set ( lfY , TmpVar[varY],MPFR_RNDD);
      }
      mpfr_add (lfS , lfS , lfZ , MPFR_RNDD);
      mpfr_sqr (lfTmp , lfZ , MPFR_RNDD);
      mpfr_add (lfSC , lfSC , lfTmp , MPFR_RNDD);
      mpfr_add (lfS2 , lfS2 , lfZ , MPFR_RNDD);
      mpfr_sub (lfS2 , lfS2 , lfY , MPFR_RNDD);
      //lfSC2=lfSC2+(lfZ-lfY)*(lfZ-lfY);
      mpfr_sub (lfTmp , lfZ , lfY , MPFR_RNDD);
      mpfr_sqr (lfTmp , lfTmp , MPFR_RNDD);
      mpfr_add (lfSC2 , lfSC2 , lfTmp , MPFR_RNDD);
      //lfP=lfP+lfZ*lfY;
      mpfr_mul (lfTmp , lfZ , lfY , MPFR_RNDD);
      mpfr_add (lfP , lfP , lfTmp , MPFR_RNDD);
    } // fin while
    // calcul ecart type de (Z-variable)
    //lfTmp=(lfSC2/LPoints-lfS2*lfS2/LPoints/LPoints);
    mpfr_sqr(lfTmp2 , lfS2 , MPFR_RNDD);
    mpfr_div_si(lfTmp2 , lfTmp2 , LPoints*LPoints , MPFR_RNDD);
    mpfr_div_si(lfTmp , lfSC2 , LPoints , MPFR_RNDD);
    mpfr_sub(lfTmp , lfTmp , lfTmp2 , MPFR_RNDD);
    if (mpfr_sgn(lfTmp) >0) mpfr_sqrt (lfTmp , lfTmp , MPFR_RNDD);
    else mpfr_set_si (lfTmp , 0 , MPFR_RNDD);
    ModelRegLin.setData(ligne,2,QString("%1").arg(mpfr_get_ld(lfTmp,MPFR_RNDD)));
    // calcul correlation Z et variable
    // d'abord calcul ecart type de Z :
    //lfTmp=lfSC/LPoints-lfS*lfS/LPoints/LPoints;
    mpfr_sqr(lfTmp2 , lfS , MPFR_RNDD);
    mpfr_div_si(lfTmp2 , lfTmp2 , LPoints*LPoints , MPFR_RNDD);
    mpfr_div_si(lfTmp , lfSC , LPoints , MPFR_RNDD);
    mpfr_sub(lfTmp , lfTmp , lfTmp2 , MPFR_RNDD);

    if (mpfr_sgn(lfTmp) >0) mpfr_sqrt(lfEcart,lfTmp , MPFR_RNDD);
    else mpfr_set_si (lfEcart , 0 , MPFR_RNDD);
    //lfTmp=lfP/LPoints-lfS*TmpSommes[varY]/LPoints/LPoints;
    mpfr_mul(lfTmp2 , lfS , TmpSommes[varY] , MPFR_RNDD);
    mpfr_div_si(lfTmp2 , lfTmp2 , LPoints*LPoints , MPFR_RNDD);
    mpfr_div_si(lfTmp , lfP , LPoints , MPFR_RNDD);
    mpfr_sub(lfTmp , lfTmp , lfTmp2 , MPFR_RNDD);
    if (( mpfr_sgn(TmpEcart[varY]) != 0) && (mpfr_sgn(lfEcart) >0))
    {
      mpfr_div(lfTmp , lfTmp , TmpEcart[varY] , MPFR_RNDD);
      mpfr_div(lfTmp , lfTmp , lfEcart , MPFR_RNDD);
    }
    else mpfr_set_si (lfTmp , 0 , MPFR_RNDD);
    mpfr_abs(lfTmp , lfTmp , MPFR_RNDD);
    ModelRegLin.setData(ligne,3,QString("%1").arg(mpfr_get_ld(lfTmp , MPFR_RNDD)));
  mpfr_clears(lfTmp, lfTmp2, constante, moy, (mpfr_ptr)NULL);
  mpfr_clears(lfS,lfSC,lfS2,lfSC2,lfP,lfZ,lfEcart,lfY, (mpfr_ptr)NULL);
}

// fait les régressions linéaires en ajoutant une variable à celles déjà sélectionnées
// tVars = tableau des variables imposées
// nbvars = nb de variables total (on a donc nbvars-1 variables déjà dans le tableau)
void MainWindow::RegLins(int *tVars, int nbvars)
{
 int varY;// numéro de la variable à expliquer
 QString formule,tmpstr;
 int i,x;
 int ligne;//N° de ligne dans la QTableWidget;
  ligne=nbvars-1;
  varY=ui->SB_Reg_V0->value()-1;
  // on calcule la droite la plus proche pour chaque variable non traitée
  for (x=0 ; x<NbVar ; x++)
  {
    if ((! TVarIsNum[x]) || (x==varY)) continue; // sauter les variables non numériques et varY
    // sauter les variables déjà intégrées
    for (i=0 ; i<nbvars-1 ; i++)
       if ((x==tVars[i]) || (varY==x)) break;
    // si on est sorti de la boucle précédente par le break, on saute cette variable :
    if ( (i<nbvars-1) && ((x==tVars[i]) || (varY==x))) continue;
    tVars[nbvars-1]= x;
    RegLin(tVars,nbvars,ligne);
    //ui->TV_RegLin->setItem(ligne,3,new QTableWidgetItem(lfTmp));
    ligne++;
  }//for x
  ModelRegLin.sortN(3,nbvars-1,0,Qt::DescendingOrder); // trier
}

// calcul des régressions linéaires
void MainWindow::on_PBRegLin_clicked()
{
 int nbVars;
 int tVars[MAXVAR];
  ModelRegLin.setNbHeader(1);
  ModelRegLin.clearData();
  ModelRegLin.header1 << "Variables"<<"formule"<<"EC(f-variable)"<<"abs(corr)";
  for (int i=1 ; i<=ui->SBNbImp->value() ; i++)
    ModelRegLin.header1 << QString("V%1").arg(i);
  if(ui->SBNbImp->value() >0)
  {
    tVars[0]=ui->SBVar1->value()-1;
    RegLin(tVars,1,0);
  }
  if(ui->SBNbImp->value() >1)
  {
    tVars[1]=ui->SBVar2->value()-1;
    RegLin(tVars,2,1);
  }
  if(ui->SBNbImp->value() >2)
  {
    tVars[2]=ui->SBVar3->value()-1;
    RegLin(tVars,3,2);
  }
  if(ui->SBNbImp->value() >3)
  {
    tVars[3]=ui->SBVar4->value()-1;
    RegLin(tVars,4,3);
  }
  if(ui->SBNbImp->value() >4)
  {
    tVars[4]=ui->SBVar5->value()-1;
    RegLin(tVars,5,4);
  }
  if(ui->SBNbImp->value() >5)
  {
    tVars[5]=ui->SBVar6->value()-1;
    RegLin(tVars,6,5);
  }
  if(ui->SBNbImp->value() >6)
  {
    tVars[6]=ui->SBVar7->value()-1;
    RegLin(tVars,7,6);
  }
  if(ui->SBNbImp->value() >7)
  {
    tVars[7]=ui->SBVar8->value()-1;
    RegLin(tVars,8,7);
  }
  if(ui->SBNbImp->value() >8)
  {
    tVars[8]=ui->SBVar9->value()-1;
    RegLin(tVars,9,8);
  }
  if(ui->SBNbImp->value() >9)
  {
    tVars[9]=ui->SBVar10->value()-1;
    RegLin(tVars,10,9);
  }
  for (nbVars=ui->SBNbImp->value()+1 ; nbVars <= ui->SBNbVars->value() ; nbVars++)
  {
    RegLins(tVars,nbVars);
    tVars[nbVars-1] = ModelRegLin.data(nbVars-1,nbVars+3).toInt()-1;
  }
  ui->TV_RegLin->setModel(&ModelRegLin);
}

void MainWindow::on_CB_kapo_currentIndexChanged(int index)
{
  ModelDatoj.setNbHeader(index);
}

void MainWindow::on_SBNbImp_valueChanged(int arg1)
{
    ui->SBVar1->setEnabled((arg1>=1)?true:false);
    ui->SBVar2->setEnabled((arg1>=2)?true:false);
    ui->SBVar3->setEnabled((arg1>=3)?true:false);
    ui->SBVar4->setEnabled((arg1>=4)?true:false);
    ui->SBVar5->setEnabled((arg1>=5)?true:false);
    ui->SBVar6->setEnabled((arg1>=6)?true:false);
    ui->SBVar7->setEnabled((arg1>=7)?true:false);
    ui->SBVar8->setEnabled((arg1>=8)?true:false);
    ui->SBVar9->setEnabled((arg1>=9)?true:false);
    ui->SBVar10->setEnabled((arg1>=10)?true:false);
}

void MainWindow::on_PBForigu_clicked()
{
 int Kol;
  //Kol = ui->TV_Datoj->selectionModel()->selectedColumns()[0].column();
  Kol = ui->TV_Datoj->selectionModel()->currentIndex().column();
  ModelDatoj.removeKol(Kol);
  ModelDatoj.headerDataChanged(Qt::Horizontal, 0, ModelDatoj.header1.count());
}

void MainWindow::on_PBAldonu_clicked()
{
 int Kol;
  Kol = ModelDatoj.columnCount();
  litNomsVar();

  QList<struct TTok> evalTokens;
  evalExpr(ui->LEFormule->text(),getvars,&evalTokens );
  for (int i=0 ; i<ModelDatoj.rowCount() ; i++ )
  {
    litVar(i);
    ModelDatoj.setData(i, Kol, mpfr_get_d(evalTok(getvari,&evalTokens), MPFR_RNDD));
  }
  if(ModelDatoj.getNbHeader()>=1) ModelDatoj.header1 << ui->LEFormule->text().arg(Kol+1);
  ModelDatoj.headerDataChanged(Qt::Horizontal, 0, ModelDatoj.header1.count());
}

static void remplitmatrice(int n,mpfr_t tlfSXk[], mpfr_t tlfSXkY[],int nbPoints)
{
  for ( int i=0 ; i<=n ; i++)
  {
    for (int j=0 ; j<=n ; j++)
    {
      mpfr_div_si ( TmpMat[i][j] , tlfSXk[j+i] , nbPoints , MPFR_RNDD);
      //TmpMat[i][n+1]= -tlfSXkY[i]/nbPoints;
      mpfr_div_si (TmpMat[i][n+1] , tlfSXkY[i] , nbPoints , MPFR_RNDD);
      mpfr_neg (TmpMat[i][n+1] , TmpMat[i][n+1] , MPFR_RNDD);
    }
  }
}

void MainWindow::on_PBGraf_clicked()
{
  if(!Donnees) return;
 QGraphicsScene *scene = new QGraphicsScene(this);
 QGraphicsTextItem *text;
 QGraphicsLineItem *line;
 ui->GVGraf->setScene(scene);
 ui->GVGraf->show();

 QBrush redBrush(Qt::red);
 QBrush greenBrush(Qt::green);
 QBrush blueBrush(Qt::blue);
 QPen outlinePen(Qt::black);
 outlinePen.setWidth(2);
 QPen pointPen(Qt::red);
 pointPen.setWidth(1);
 QPen moyPen(Qt::blue);
 moyPen.setWidth(2);
 QPen polyPen(Qt::green);
 polyPen.setWidth(1);

  DerPoly=ui->SBDerPoly->value();
  // calcul des polynômes : préparation
  mpfr_t lfTmp , X , Y ,totX, totY ;
  mpfr_inits2 ( PREC , lfTmp , X , Y ,totX, totY , (mpfr_ptr)NULL );
  mpfr_t TmpSXk[MAXPOLY*2+2];
  mpfr_t TmpSXkY[MAXPOLY*2+2];
  for (int i=0 ; i<=2*DerPoly ; i++)
  {
    mpfr_inits2 (PREC , TmpSXk[i] , TmpSXkY[i] , (mpfr_ptr)NULL);
    mpfr_set_si (TmpSXk[i] , 0 , MPFR_RNDD);
    mpfr_set_si (TmpSXkY[i] , 0 , MPFR_RNDD);
  }

  // dessin du nuage de points :
 qreal W(ui->GVGraf->width());
 qreal H(ui->GVGraf->height());
 int varX=ui->SBGraVarX->value()-1;
 int varY=ui->SBGraVarY->value()-1;
  ModelDatoj.sortN(varX,0,0,Qt::AscendingOrder); // trier
  double moyX,minX,maxX,moyY,minY,maxY;
  moyX = mpfr_get_d(TmpSommes[varX] , MPFR_RNDD)/LCount;
  minX=moyX-2* mpfr_get_d(TmpEcart[varX] , MPFR_RNDD);
  maxX=moyX+2* mpfr_get_d(TmpEcart[varX] , MPFR_RNDD);
  moyY = mpfr_get_d(TmpSommes[varY] , MPFR_RNDD)/LCount;
  minY=moyY-2* mpfr_get_d(TmpEcart[varY] , MPFR_RNDD);
  maxY=moyY+2* mpfr_get_d(TmpEcart[varY] , MPFR_RNDD);
  qreal grafX=(moyX-minX)*W/(maxX-minX);
  qreal grafY=(maxY-moyY)*H/(maxY-minY);

  scene->addLine(2,grafY,W-2,grafY,outlinePen);
  scene->addLine(grafX,H-2,grafX,2,outlinePen);
  text = scene->addText(QString("X=%1").arg(minX), QFont("Arial", 8) );
  text->setPos(1,grafY);
  text = scene->addText(QString("X=%1").arg(maxX), QFont("Arial", 8) );
  text->setPos(W - text->boundingRect().width()-1,grafY);
  text = scene->addText(QString("Y=%1").arg(maxY), QFont("Arial", 8) );
  text->setPos(grafX,1);
  text = scene->addText(QString("Y=%1").arg(minY), QFont("Arial", 8) );
  text->setPos(grafX,H - text->boundingRect().height()-1);
  int tailleEch=ModelDatoj.rowCount()/W*10;
  int nbEch=0;
  mpfr_set_ui ( totX , 0 , MPFR_RNDD);
  mpfr_set_ui ( totY , 0 , MPFR_RNDD);

  for (int i=0 ; i<ModelDatoj.rowCount() ; i++ )
  {
    litVar(i);
    mpfr_set ( X , TmpVar[varX] , MPFR_RNDD);
    mpfr_set ( Y , TmpVar[varY] , MPFR_RNDD);
    mpfr_add ( totX , totX , X , MPFR_RNDD);
    mpfr_add ( totY , totY , Y , MPFR_RNDD);
    if (++nbEch >= tailleEch)
    {
      double moyX=  mpfr_get_d(totX , MPFR_RNDD)/nbEch;
      double moyY = mpfr_get_d(totY , MPFR_RNDD)/nbEch;
//      if ((minX<moyX && moyX<maxX) && (minY<moyY && moyY<maxY))
      {
        grafX=(moyX-minX)*W/(maxX-minX);
        grafY=(maxY-moyY)*H/(maxY-minY);
        scene->addLine(grafX-2,grafY,grafX+2,grafY,moyPen);
        line = scene->addLine(grafX,grafY-2,grafX,grafY+2,moyPen);
        line->setToolTip(QString("X=%1,Y=%2").arg(moyX).arg(moyY));
      }
      mpfr_set_ui ( totX , 0 , MPFR_RNDD);
      mpfr_set_ui ( totY , 0 , MPFR_RNDD);
      nbEch=0;
    }
    grafX=(mpfr_get_d(X,MPFR_RNDD)-minX)*W/(maxX-minX);
    grafY=(maxY-mpfr_get_d(Y,MPFR_RNDD))*H/(maxY-minY);
//    if ((minX<X && X<maxX) && (minY<Y && Y<maxY))
    {
        //scene->addLine(grafX-1,grafY,grafX+1,grafY,outlinePen);
        line = scene->addLine(grafX,grafY,grafX,grafY,pointPen);
        line->setToolTip(QString("X=%1,Y=%2").arg(mpfr_get_d(X , MPFR_RNDD)).arg(mpfr_get_d(Y , MPFR_RNDD)));
    }
    // préparation polynômes :
    mpfr_set_ui ( lfTmp , 1 , MPFR_RNDD);
    for (int j=0 ; j<=2*DerPoly ; j++)
    {
      mpfr_add ( TmpSXk[j] , TmpSXk[j] , lfTmp , MPFR_RNDD);
      mpfr_mul ( lfTmp , lfTmp , TmpVar[varX] , MPFR_RNDD);
    }
    mpfr_set ( lfTmp , TmpVar[varY] , MPFR_RNDD);
    for (int j=0 ; j<=DerPoly ; j++)
    {
      mpfr_add ( TmpSXkY[j] , TmpSXkY[j] , lfTmp , MPFR_RNDD);
      mpfr_mul ( lfTmp , lfTmp , TmpVar[varX] , MPFR_RNDD);
    }

  }
  // calcul des polynômes :
  ModelPoly.setNbHeader(2);
  ModelPoly.clearData();

  for (int i=0 ; i<=DerPoly ; i++)
  {
    remplitmatrice(i,TmpSXk,TmpSXkY,LPoints);
    resoutMatrice(i);
    // affichage des polynômes :
    ModelPoly.header1 << QString("P%1").arg(i);     // horizontal header
    ModelPoly.header2 << QString("Polynome de degré %1").arg(i);     // horizontal header
    //SGPoly.cells[i+1,0]:='P'+IntTostr(i);
    // affichage des coefficients :
    QString formule="";
    QString degre="1";
    for (int j=0 ; j<= i ; j++)
    {
      ModelPoly.setData(j,i,QString("%1").arg(-mpfr_get_d(TmpMat[j][i+1] , MPFR_RNDD)));
      formule.append( QString("%1*%2").arg(degre).arg(-mpfr_get_d(TmpMat[j][i+1] , MPFR_RNDD)));
      if(j==0) degre=QString("+:%1").arg(varX+1);
      else degre.append(QString("*:%1").arg(varX+1));
    }
    ModelPoly.setData(DerPoly+1,i,formule);
    //  SGPoly.cells[i+1,j+1]:=floatToStr(-TmpMat[j,i+1]);
  }
  ui->TV_Poly->setModel(&ModelPoly);
  // dessin des Polynômes :
  // degré 1 :
  qreal realY = ModelPoly.data(0,1).toDouble()+minX*ModelPoly.data(1,1).toDouble();
  qreal realY2 = ModelPoly.data(0,1).toDouble()+maxX*ModelPoly.data(1,1).toDouble();
  grafY=(maxY-realY)*H/(maxY-minY);
  qreal grafY2=(maxY-realY2)*H/(maxY-minY);
  line = scene->addLine(0,grafY,W,grafY2,polyPen);
  line->setToolTip(QString("poly 1"));
  for (int grafX=1 ; grafX<W-1 ; grafX++)
  {
      //    grafX=(X-minX)*W/(maxX-minX);
    qreal realX=minX+(grafX*1.0)/W*(maxX-minX);
    qreal realY;
    for (int degre=2 ; degre<= DerPoly ; degre++)
    {
        realY=ModelPoly.data(0,degre).toDouble();
        qreal Xn=realX;
        for (int i=1 ; i<= degre ; i++)
        {
          realY += ModelPoly.data(i,degre).toDouble()*Xn;
          Xn *= realX;
        }
        grafY=(maxY-realY)*H/(maxY-minY);
        line = scene->addLine(grafX,grafY,grafX,grafY,polyPen);
        line->setToolTip(QString("poly %1").arg(degre));
    }

  }
  mpfr_clears ( lfTmp , X , Y ,totX, totY , (mpfr_ptr)NULL );
  for (int i=0 ; i<=2*DerPoly ; i++)
  {
    mpfr_clears ( TmpSXk[i] , TmpSXkY[i] , (mpfr_ptr)NULL);
  }
}

void MainWindow::on_SBNbImp_textChanged(const QString &arg1)
{

}
