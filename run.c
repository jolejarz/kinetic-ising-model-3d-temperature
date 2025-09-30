/**************************************************************
***************************************************************
*** 
***   run.c
***
***   Jason Olejarz
***   2011-01-25
***
***   This file contains the core calculations for evolving the interfaces.
***
***************************************************************
**************************************************************/

#include "includes.h"

short int run14 (short int (*step[])(), short int step_size, void *data[], void *data_parameters[], short int data_size, struct run_parameters *parameters, short int set_arrays)
{
	// Load all parameter values.
	struct rng_struct *rng_struct=parameters->rng_struct;
	int xlen=parameters->xlen;
	int ylen=parameters->ylen;
	int zlen=parameters->zlen;
	short int *spins_initial=parameters->spins_initial;
	short int *spins=parameters->spins;
	short int *state_initial=parameters->state_initial;
	short int *state=parameters->state;
	int *map[14];
	int *index[14];
	double temp=parameters->temp;
	double bias=parameters->bias;

	short int result, step_index=0, evolve_continue=1;

	// A random number between 0 inclusive and 1 exclusive is stored here.
	double random_number;
	
	int a, b, i, j;

	int x, y, z;

	int xminus;
	int xplus;
	int yminus;
	int yplus;
	int zminus;
	int zplus;

	int area=xlen*ylen;
	int size=area*xlen;

	// If the values of `temp' and/or `bias' are changed by an external function, then the
	// probabilities of selecting spins of different types must be recomputed.
	//
	// These are set to `1' if the probabilities of selecting spins of different
	// energies need updating.
	//
	// If only `update_prob_num' is set to `1', then the probabilities are the same,
	// but the sum of probabilities array must be updated.
	//
	short int update_prob=0;	// For run14, the probabilities are specified externally.
	short int update_prob_num=1;
	
	for (i=0; i<14; i++)
	{
		map[i]=parameters->map[i];
		index[i]=parameters->index[i];
	}
	
	// The probabilities of flipping spins with different energies are stored here.
	double prob[14];
	double prob_num[14];
	int prob_num_type[14];
	
	// The number of spins of different types is stored here.
	int number_of_spin_types;

	// The positions of the six spins neighboring the selected spin are stored here.
	int position[7];

	// The energies of the selected spins before and after the flip are stored here.
	int type_start[7];
	int type_end[7];

	// The numbers of spins with different energies before the previous step are saved here.
	// These numbers are used to determine if the number of spin types increases or decreases.
	int active[14];
	
	int holes[14][7]={};
	int holes_count[14]={};

	if (set_arrays==1)
	{
		memcpy (spins, spins_initial, sizeof(short int)*xlen*ylen*zlen);
		memcpy (state, state_initial, sizeof(short int)*xlen*ylen*zlen);

		for (i=0; i<14; i++)
		{
			*(index[i])=0;
		}

		for (j=0; j<xlen*ylen*zlen; j++)
		{
			for (i=0; i<14; i++)
			{
				*(index[i]+1+j)=0;
				*(map[i]+j)=0;
			}
		}

		// Determine the type of each spin.
		for (z=0; z<zlen; z++)
		{
			for (y=0; y<ylen; y++)
			{
				for (x=0; x<xlen; x++)
				{
					// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
					if (x==0) xminus=xlen-1;
					else xminus=x-1;
					if (x==xlen-1) xplus=0;
					else xplus=x+1;
					if (y==0) yminus=ylen-1;
					else yminus=y-1;
					if (y==ylen-1) yplus=0;
					else yplus=y+1;
					if (z==0) zminus=zlen-1;
					else zminus=z-1;
					if (z==zlen-1) zplus=0;
					else zplus=z+1;

					// Save the type of this spin (between 0 and 13).
					*(state+x+y*xlen+z*area)=((*(spins+x+y*xlen+z*area))+1)/2+
						6-(*(spins+x+y*xlen+z*area)*
						(*(spins+xminus+y*xlen+z*area)+
						 *(spins+xplus+y*xlen+z*area)+
						 *(spins+x+yminus*xlen+z*area)+
						 *(spins+x+yplus*xlen+z*area)+
						 *(spins+x+y*xlen+zminus*area)+
						 *(spins+x+y*xlen+zplus*area)));

					// Add this spin to the correct list.
					(*index[*(state+x+y*xlen+z*area)])++;
					*(index[*(state+x+y*xlen+z*area)]+*index[*(state+x+y*xlen+z*area)])=x+y*xlen+z*area;
					*(map[*(state+x+y*xlen+z*area)]+x+y*xlen+z*area)=*index[*(state+x+y*xlen+z*area)];
				}
			}
		}

		// Determine the energy and magnetization of the system.
		parameters->mag=0;
		parameters->energy=0;
		for (i=0; i<size; i++)
		{
			z=(int)(i/area);
			y=(int)((i-z*area)/xlen);
			x=(int)(i-z*area-y*xlen);

			if (x==xlen-1) position[0]=y*xlen+z*area;
			else position[0]=x+1+y*xlen+z*area;
			if (y==ylen-1) position[1]=x+z*area;
			else position[1]=x+(y+1)*xlen+z*area;
			if (z==zlen-1) position[2]=x+y*xlen;
			else position[2]=x+y*xlen+(z+1)*area;

			parameters->energy+=bias*(*(spins+i));
			for (j=0; j<3; j++)
			{
				parameters->energy-=*(spins+i)*(*(spins+position[j]));
			}
			
			parameters->mag+=*(spins+i);
		}
		// This ensures that, with no bias field, the energy is between 0 (ground state) and
		// 6*(number of spins) (antiferromagnetic state).
		parameters->energy+=3*size;
	}

	parameters->steps=0;
	parameters->time=0;
	
	parameters->coordinate=0;
	parameters->move=0;

	// Send 'begin' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_begin, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	// If both 'maxsteps' and 'maxtime' are zero, then there is nothing to do.
	if (parameters->maxsteps==0 && parameters->maxtime==0) return 0;
	
	number_of_spin_types=0;
	for (i=0; i<14; i++)
	{
		active[i]=*index[i];
		if (*index[i]!=0)
		{
			number_of_spin_types++;
		}

		// Set the probability arrays.
		// This is used for correctly computing the time increment on the first step.
		prob[i]=parameters->prob[i];
	}

	// Set the probability arrays.
	// This is used for correctly computing the time increment on the first step.
/*
	if (temp>0)
	{
		for (i=0; i<14; i++)
		{
			prob[i]=1/(double)(1+exp((2*bias*(2*(i%2)-1)+4*(3-i/2))/temp));
		}
	}
	else
	{
		for (i=0; i<6; i++)
		{
			prob[i]=0;
			prob[i+8]=1;
		}

		if (bias>0)
		{
			prob[6]=1;
			prob[7]=0;
		}
		else if (bias<0)
		{
			prob[6]=0;
			prob[7]=1;
		}
		else
		{
			prob[6]=0.5;
			prob[7]=0.5;
		}
	}
*/

	do
	{
		// Increment the number of steps.
		(parameters->steps)++;

		// Update the time elapsed.  The time increment is drawn from an
		// exponential distribution.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);
		(parameters->time)+=(double)(-log(1-random_number)/(active[0]*prob[0]+active[1]*prob[1]+active[2]*prob[2]+active[3]*prob[3]+active[4]*prob[4]+active[5]*prob[5]+active[6]*prob[6]+active[7]*prob[7]+active[8]*prob[8]+active[9]*prob[9]+active[10]*prob[10]+active[11]*prob[11]+active[12]*prob[12]+active[13]*prob[13]));

		// Check if the probabilities of flipping spins of different types must be recomputed.
		if (update_prob==1)
		{
			if (temp>0)
			{
				for (i=0; i<14; i++)
				{
					prob[i]=1/(double)(1+exp((2*bias*(2*(i%2)-1)+4*(3-i/2))/temp));
				}
			}
			else
			{
				for (i=0; i<6; i++)
				{
					prob[i]=0;
					prob[i+8]=1;
				}

				if (bias>0)
				{
					prob[6]=1;
					prob[7]=0;
				}
				else if (bias<0)
				{
					prob[6]=0;
					prob[7]=1;
				}
				else
				{
					prob[6]=0.5;
					prob[7]=0.5;
				}
			}
			update_prob=0;
		}
		
		// Check if the sum of probabilities array must be updated.
		if (update_prob_num==1)
		{
			j=0;
			for (i=0; i<14; i++)
			{
				if (*index[i]!=0)
				{
					if (j==0) prob_num[j]=(*index[i])*prob[i];
					else prob_num[j]=prob_num[j-1]+(*index[i])*prob[i];
					
					prob_num_type[j]=i;
					j++;
				}
								
				// Check if all spin types in the system are included in the `prob_num' array.
				if (j==number_of_spin_types) break;
			}
			
			// Rescale the `prob_num' array so that any random number between 0 and 1 points
			// to a spin type.
			for (i=0; i<j-1; i++)
			{
				prob_num[i]=prob_num[i]/prob_num[j-1];
			}
			prob_num[j-1]=1;
			
			update_prob_num=0;
		}

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Determine the energy of the spin that is selected to flip.
		// Also determine the energy of the spin after it is flipped.
		for (j=0; j<number_of_spin_types; j++)
		{
			if (prob_num[j]>random_number) break;
		}

		type_start[0]=prob_num_type[j];
		type_end[0]=13-type_start[0];

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Choose a spin to flip.	
		j=1+(int)((*index[type_start[0]])*random_number);
		position[0]=*(index[type_start[0]]+j);

		// Get the x, y, and z coordinates of the selected spin.
		z=(int)(position[0]/area);
		y=(int)((position[0]-z*area)/xlen);
		x=(int)(position[0]-z*area-y*xlen);

		// Flip the spin.
		*(spins+position[0])=-*(spins+position[0]);
		
		// Record the flip.
		parameters->coordinate=position[0];
		parameters->move=*(spins+position[0]);

		// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
		if (x==0) position[1]=xlen-1+y*xlen+z*area;
		else position[1]=x-1+y*xlen+z*area;
		if (x==xlen-1) position[2]=y*xlen+z*area;
		else position[2]=x+1+y*xlen+z*area;
		if (y==0) position[3]=x+(ylen-1)*xlen+z*area;
		else position[3]=x+(y-1)*xlen+z*area;
		if (y==ylen-1) position[4]=x+z*area;
		else position[4]=x+(y+1)*xlen+z*area;
		if (z==0) position[5]=x+y*xlen+(zlen-1)*area;
		else position[5]=x+y*xlen+(z-1)*area;
		if (z==zlen-1) position[6]=x+y*xlen;
		else position[6]=x+y*xlen+(z+1)*area;

		// Save the starting and ending energies of the six neighboring spins.
		for (i=1; i<7; i++)
		{
			type_start[i]=*(state+position[i]);
			type_end[i]=type_start[i]-2*(*(spins+position[i]))*(*(spins+position[0]));
		}

		// Update the map and index arrays for the selected spin and its six neighboring spins.
		for (i=0; i<7; i++)
		{
			*(index[type_start[i]]+*(map[type_start[i]]+position[i]))=0;
			holes[type_start[i]][holes_count[type_start[i]]++]=*(map[type_start[i]]+position[i]);
			*(map[type_start[i]]+position[i])=0;

			(*index[type_end[i]])++;
			*(index[type_end[i]]+*index[type_end[i]])=position[i];
			*(map[type_end[i]]+position[i])=*index[type_end[i]];

			*(state+position[i])=type_end[i];
		}

		// Fill in holes in the active spins arrays.		
		for (i=0; i<14; i++)
		{
			holes_count[i]--;
			while (holes_count[i]>=0)
			{
				if (*(index[i]+*index[i])!=0 || (*(index[i]+*index[i])==0 && *map[i]==*index[i]))
				{
					*(index[i]+holes[i][holes_count[i]])=*(index[i]+*index[i]);
					*(map[i]+*(index[i]+*index[i]))=holes[i][holes_count[i]];
					*(index[i]+*index[i])=0;
					holes[i][holes_count[i]]=0;
				}
				else
				{
					for (a=0; a<6; a++)
					{
						if (holes[i][a]==*index[i])
						{
							for (b=a; b<6; b++)
							{
								holes[i][b]=holes[i][b+1];
							}
							break;
						}
					}
				}
				
				(*index[i])--;
				holes_count[i]--;

				if (*index[i]==0) break;
			}
			holes_count[i]=0;
		}

		// Check if the sum of probabilities array needs updating.
		for (i=0; i<14; i++)
		{
			if (active[i]!=*index[i])
			{
				update_prob_num=1;
				
				if (active[i]!=0 && *index[i]==0) number_of_spin_types--;
				if (active[i]==0 && *index[i]!=0) number_of_spin_types++;
			}
		}
		
		for (i=0; i<14; i++)
		{
			active[i]=*index[i];
		}

		// Update the energy and magnetization.
		parameters->energy+=2*bias*(2*(type_start[0]%2)-1)+4*(3-type_start[0]/2);
		parameters->mag+=2*(*(spins+position[0]));
		
		// Do intermediate processing.
		if (step!=0)
		{
			while (step[step_index]!=0 && step_index<step_size)
			{
				result=step[step_index++](command_run, 0, data, data_parameters, data_size, parameters);
				if (result==result_error) return result_error;
				else if (result==result_done) {evolve_continue=0; break;}
			}
			step_index=0;
		}
		
		// If either `temp' or `bias' was changed by an external function,
		// then the probabilities need updating.
		if (parameters->temp!=temp || parameters->bias!=bias)
		{
			update_prob=1;
			update_prob_num=1;
		}
	}
	while (evolve_continue==1 &&
		(temp>0 || (bias>=0 && *index[6]>0) || (bias<=0 && *index[7]>0) || *index[8]>0 || *index[9]>0 || *index[10]>0 || *index[11]>0 || *index[12]>0 || *index[13]>0) &&
		((parameters->steps>0 && parameters->steps<parameters->maxsteps) ||
		(parameters->time>0 && parameters->time<parameters->maxtime)));

	// Send 'end' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_end, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	return 0;
}

short int run7 (short int (*step[])(), short int step_size, void *data[], void *data_parameters[], short int data_size, struct run_parameters *parameters, short int set_arrays)
{
	// Load all parameter values.
	struct rng_struct *rng_struct=parameters->rng_struct;
	int xlen=parameters->xlen;
	int ylen=parameters->ylen;
	int zlen=parameters->zlen;
	short int *spins_initial=parameters->spins_initial;
	short int *spins=parameters->spins;
	short int *state_initial=parameters->state_initial;
	short int *state=parameters->state;
	int *map[7];
	int *index[7];
	double temp=parameters->temp;
	double bias=parameters->bias;

	short int result, step_index=0, evolve_continue=1;

	// A random number between 0 inclusive and 1 exclusive is stored here.
	double random_number;
	
	int a, b, i, j;

	int x, y, z;

	int xminus;
	int xplus;
	int yminus;
	int yplus;
	int zminus;
	int zplus;

	int area=xlen*ylen;
	int size=area*zlen;

	// If the values of `temp' and/or `bias' are changed by an external function, then the
	// probabilities of selecting spins of different types must be recomputed.
	//
	// These are set to `1' if the probabilities of selecting spins of different
	// energies need updating.
	//
	// If only `update_prob_num' is set to `1', then the probabilities are the same,
	// but the sum of probabilities array must be updated.
	//
	short int update_prob=1;
	short int update_prob_num=1;
	
	for (i=0; i<7; i++)
	{
		map[i]=parameters->map[i];
		index[i]=parameters->index[i];
	}

	// The probabilities of flipping spins with different energies are stored here.
	double prob[7];
	double prob_num[7];
	int prob_num_type[7];
	
	// The number of spins of different types is stored here.
	int number_of_spin_types;

	// The positions of the six spins neighboring the selected spin are stored here.
	int position[7];

	// The energies of the selected spins before and after the flip are stored here.
	int type_start[7];
	int type_end[7];

	// The numbers of spins with different energies before the previous step are saved here.
	// These numbers are used to determine if the number of spin types increases or decreases.
	int active[7];
	
	int holes[7][7]={};
	int holes_count[7]={};

	if (set_arrays==1)
	{
		memcpy (spins, spins_initial, sizeof(short int)*xlen*ylen*zlen);
		memcpy (state, state_initial, sizeof(short int)*xlen*ylen*zlen);

		for (i=0; i<7; i++)
		{
			*(index[i])=0;
		}

		for (j=0; j<xlen*ylen*zlen; j++)
		{
			for (i=0; i<7; i++)
			{
				*(index[i]+1+j)=0;
				*(map[i]+j)=0;
			}
		}

		// Determine the type of each spin.
		for (z=0; z<zlen; z++)
		{
			for (y=0; y<ylen; y++)
			{
				for (x=0; x<xlen; x++)
				{
					// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
					if (x==0) xminus=xlen-1;
					else xminus=x-1;
					if (x==xlen-1) xplus=0;
					else xplus=x+1;
					if (y==0) yminus=ylen-1;
					else yminus=y-1;
					if (y==ylen-1) yplus=0;
					else yplus=y+1;
					if (z==0) zminus=zlen-1;
					else zminus=z-1;
					if (z==zlen-1) zplus=0;
					else zplus=z+1;

					// Save the type of this spin (between 0 and 6).
					*(state+x+y*xlen+z*area)=
						(6-(*(spins+x+y*xlen+z*area)*
						(*(spins+xminus+y*xlen+z*area)+
						 *(spins+xplus+y*xlen+z*area)+
						 *(spins+x+yminus*xlen+z*area)+
						 *(spins+x+yplus*xlen+z*area)+
						 *(spins+x+y*xlen+zminus*area)+
						 *(spins+x+y*xlen+zplus*area))))/2;

					// Add this spin to the correct list.
					(*index[*(state+x+y*xlen+z*area)])++;
					*(index[*(state+x+y*xlen+z*area)]+*index[*(state+x+y*xlen+z*area)])=x+y*xlen+z*area;
					*(map[*(state+x+y*xlen+z*area)]+x+y*xlen+z*area)=*index[*(state+x+y*xlen+z*area)];
				}
			}
		}

		// Determine the energy and magnetization of the system.
		parameters->mag=0;
		parameters->energy=0;
		for (i=0; i<size; i++)
		{
			z=(int)(i/area);
			y=(int)((i-z*area)/xlen);
			x=(int)(i-z*area-y*xlen);

			if (x==xlen-1) position[0]=y*xlen+z*area;
			else position[0]=x+1+y*xlen+z*area;
			if (y==ylen-1) position[1]=x+z*area;
			else position[1]=x+(y+1)*xlen+z*area;
			if (z==zlen-1) position[2]=x+y*xlen;
			else position[2]=x+y*xlen+(z+1)*area;

			parameters->energy+=bias*(*(spins+i));
			for (j=0; j<3; j++)
			{
				parameters->energy-=*(spins+i)*(*(spins+position[j]));
			}
			
			parameters->mag+=*(spins+i);
		}
		// This ensures that, with no bias field, the energy is between 0 (ground state) and
		// 6*(number of spins) (antiferromagnetic state).
		parameters->energy+=3*size;
	}

	parameters->steps=0;
	parameters->time=0;
	
	parameters->coordinate=0;
	parameters->move=0;

	// Send 'begin' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_begin, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	// If both 'maxsteps' and 'maxtime' are zero, then there is nothing to do.
	if (parameters->maxsteps==0 && parameters->maxtime==0) return 0;
	
	number_of_spin_types=0;
	for (i=0; i<7; i++)
	{
		active[i]=*index[i];
		if (*index[i]!=0)
		{
			number_of_spin_types++;
		}
	}

	// Set the probability arrays.
	// This is used for correctly computing the time increment on the first step.
	if (temp>0)
	{
		for (i=0; i<7; i++)
		{
			prob[i]=1/(double)(1+exp((4*(3-i))/temp));
		}
	}
	else
	{
		for (i=0; i<3; i++)
		{
			prob[i]=0;
			prob[i+4]=1;
		}
		prob[3]=0.5;
	}

	do
	{
		// Increment the number of steps.
		(parameters->steps)++;

		// Update the time elapsed.  The time increment is drawn from an
		// exponential distribution.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);
		(parameters->time)+=(double)(-log(1-random_number)/(active[0]*prob[0]+active[1]*prob[1]+active[2]*prob[2]+active[3]*prob[3]+active[4]*prob[4]+active[5]*prob[5]+active[6]*prob[6]));

		// Check if the probabilities of flipping spins of different types must be recomputed.
		if (update_prob==1)
		{
			if (temp>0)
			{
				for (i=0; i<7; i++)
				{
					prob[i]=1/(double)(1+exp((4*(3-i))/temp));
				}
			}
			else
			{
				for (i=0; i<3; i++)
				{
					prob[i]=0;
					prob[i+4]=1;
				}
				prob[3]=0.5;
			}
			update_prob=0;
		}

		// Check if the sum of probabilities array must be updated.
		if (update_prob_num==1)
		{
			j=0;
			for (i=0; i<7; i++)
			{
				if (*index[i]!=0)
				{
					if (j==0) prob_num[j]=(*index[i])*prob[i];
					else prob_num[j]=prob_num[j-1]+(*index[i])*prob[i];
					
					prob_num_type[j]=i;
					j++;
				}
								
				// Check if all spin types in the system are included in the `prob_num' array.
				if (j==number_of_spin_types) break;
			}
			
			// Rescale the `prob_num' array so that any random number between 0 and 1 points
			// to a spin type.
			for (i=0; i<j-1; i++)
			{
				prob_num[i]=prob_num[i]/prob_num[j-1];
			}
			prob_num[j-1]=1;
			
			update_prob_num=0;
		}

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Determine the energy of the spin that is selected to flip.
		// Also determine the energy of the spin after it is flipped.
		for (j=0; j<number_of_spin_types; j++)
		{
			if (prob_num[j]>random_number) break;
		}

		type_start[0]=prob_num_type[j];
		type_end[0]=6-type_start[0];

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Choose a spin to flip.	
		j=1+(int)((*index[type_start[0]])*random_number);
		position[0]=*(index[type_start[0]]+j);

		// Get the x, y, and z coordinates of the selected spin.
		z=(int)(position[0]/area);
		y=(int)((position[0]-z*area)/xlen);
		x=(int)(position[0]-z*area-y*xlen);

		// Flip the spin.
		*(spins+position[0])=-*(spins+position[0]);
		
		// Record the flip.
		parameters->coordinate=position[0];
		parameters->move=*(spins+position[0]);

		// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
		if (x==0) position[1]=xlen-1+y*xlen+z*area;
		else position[1]=x-1+y*xlen+z*area;
		if (x==xlen-1) position[2]=y*xlen+z*area;
		else position[2]=x+1+y*xlen+z*area;
		if (y==0) position[3]=x+(ylen-1)*xlen+z*area;
		else position[3]=x+(y-1)*xlen+z*area;
		if (y==ylen-1) position[4]=x+z*area;
		else position[4]=x+(y+1)*xlen+z*area;
		if (z==0) position[5]=x+y*xlen+(zlen-1)*area;
		else position[5]=x+y*xlen+(z-1)*area;
		if (z==zlen-1) position[6]=x+y*xlen;
		else position[6]=x+y*xlen+(z+1)*area;

		// Save the starting and ending energies of the six neighboring spins.
		for (i=1; i<7; i++)
		{
			type_start[i]=*(state+position[i]);
			type_end[i]=type_start[i]-*(spins+position[i])*(*(spins+position[0]));
		}

		// Update the map and index arrays for the selected spin and its six neighboring spins.
		for (i=0; i<7; i++)
		{
			*(index[type_start[i]]+*(map[type_start[i]]+position[i]))=0;
			holes[type_start[i]][holes_count[type_start[i]]++]=*(map[type_start[i]]+position[i]);
			*(map[type_start[i]]+position[i])=0;

			(*index[type_end[i]])++;
			*(index[type_end[i]]+*index[type_end[i]])=position[i];
			*(map[type_end[i]]+position[i])=*index[type_end[i]];

			*(state+position[i])=type_end[i];
		}

		// Fill in holes in the active spins arrays.		
		for (i=0; i<7; i++)
		{
			holes_count[i]--;
			while (holes_count[i]>=0)
			{
				if (*(index[i]+*index[i])!=0 || (*(index[i]+*index[i])==0 && *map[i]==*index[i]))
				{
					*(index[i]+holes[i][holes_count[i]])=*(index[i]+*index[i]);
					*(map[i]+*(index[i]+*index[i]))=holes[i][holes_count[i]];
					*(index[i]+*index[i])=0;
					holes[i][holes_count[i]]=0;
				}
				else
				{
					for (a=0; a<6; a++)
					{
						if (holes[i][a]==*index[i])
						{
							for (b=a; b<6; b++)
							{
								holes[i][b]=holes[i][b+1];
							}
							break;
						}
					}
				}
				
				(*index[i])--;
				holes_count[i]--;

				if (*index[i]==0) break;
			}
			holes_count[i]=0;
		}

		// Check if the sum of probabilities array needs updating.
		for (i=0; i<7; i++)
		{
			if (active[i]!=*index[i])
			{
				update_prob_num=1;
				
				if (active[i]!=0 && *index[i]==0) number_of_spin_types--;
				if (active[i]==0 && *index[i]!=0) number_of_spin_types++;
			}
		}
		
		for (i=0; i<7; i++)
		{
			active[i]=*index[i];
		}

		// Update the energy and magnetization.
		parameters->energy+=4*(3-type_start[0]);
		parameters->mag+=2*(*(spins+position[0]));
		
		// Do intermediate processing.
		if (step!=0)
		{
			while (step[step_index]!=0 && step_index<step_size)
			{
				result=step[step_index++](command_run, 0, data, data_parameters, data_size, parameters);
				if (result==result_error) return result_error;
				else if (result==result_done) {evolve_continue=0; break;}
			}
			step_index=0;
		}
		
		// If either `temp' or `bias' was changed by an external function,
		// then the probabilities need updating.
		if (parameters->temp!=temp || parameters->bias!=bias)
		{
			update_prob=1;
			update_prob_num=1;
		}
	}
	while (evolve_continue==1 &&
		(temp>0 || *index[3]>0 || *index[4]>0 || *index[5]>0 || *index[6]>0) &&
		((parameters->steps>0 && parameters->steps<parameters->maxsteps) ||
		(parameters->time>0 && parameters->time<parameters->maxtime)));

	// Send 'end' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_end, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	return 0;
}

short int run7F (short int (*step[])(), short int step_size, void *data[], void *data_parameters[], short int data_size, struct run_parameters *parameters, short int set_arrays)
{
	// This function uses free boundary conditions in all directions.

	// Load all parameter values.
	struct rng_struct *rng_struct=parameters->rng_struct;
	int xlen=parameters->xlen;
	int ylen=parameters->ylen;
	int zlen=parameters->zlen;
	short int *spins_initial=parameters->spins_initial;
	short int *spins=parameters->spins;
	short int *state_initial=parameters->state_initial;
	short int *state=parameters->state;
	int *map[22];
	int *index[22];
	double temp=parameters->temp;
	double bias=parameters->bias;

	// Spin types 0-6 are for spins in the bulk (all neighbors aligned to all neighbors misaligned).
	// Spin types 7-12 are for spins on the faces (all neighbors aligned to all neighbors misaligned).
	// Spin types 13-17 are for spins on the edges (all neighbors aligned to all neighbors misaligned).
	// Spin types 18-21 are for spins at the corners of the lattice (all neighbors aligned to all neighbors misaligned).

	short int result, step_index=0, evolve_continue=1;

	// A random number between 0 inclusive and 1 exclusive is stored here.
	double random_number;
	
	int a, b, i, j;

	int x, y, z;

	int xminus;
	int xplus;
	int yminus;
	int yplus;
	int zminus;
	int zplus;

	int area=xlen*ylen;
	int size=area*zlen;

	// If the values of `temp' and/or `bias' are changed by an external function, then the
	// probabilities of selecting spins of different types must be recomputed.
	//
	// These are set to `1' if the probabilities of selecting spins of different
	// energies need updating.
	//
	// If only `update_prob_num' is set to `1', then the probabilities are the same,
	// but the sum of probabilities array must be updated.
	//
	short int update_prob=1;
	short int update_prob_num=1;
	
	for (i=0; i<22; i++)
	{
		map[i]=parameters->map[i];
		index[i]=parameters->index[i];
	}

	// The probabilities of flipping spins with different energies are stored here.
	double prob[22];
	double prob_num[22];
	int prob_num_type[22];
	
	// The number of spins of different types is stored here.
	int number_of_spin_types;

	// The positions of the six spins neighboring the selected spin are stored here.
	int position[7];

	// This is needed with the free boundary conditions.
	short int position_present[7];

	// This counts the number of neighboring spins that are different from the current spin.
	int num_diff;

	// The energies of the selected spins before and after the flip are stored here.
	int type_start[7];
	int type_end[7];

	// The numbers of spins with different energies before the previous step are saved here.
	// These numbers are used to determine if the number of spin types increases or decreases.
	int active[22];
	
	int holes[22][7]={};
	int holes_count[22]={};

	if (set_arrays==1)
	{
		memcpy (spins, spins_initial, sizeof(short int)*xlen*ylen*zlen);
		memcpy (state, state_initial, sizeof(short int)*xlen*ylen*zlen);

		for (i=0; i<22; i++)
		{
			*(index[i])=0;
		}

		for (j=0; j<xlen*ylen*zlen; j++)
		{
			for (i=0; i<22; i++)
			{
				*(index[i]+1+j)=0;
				*(map[i]+j)=0;
			}
		}

		// Determine the type of each spin.
		for (z=0; z<zlen; z++)
		{
			for (y=0; y<ylen; y++)
			{
				for (x=0; x<xlen; x++)
				{
					// Count the number of neighboring spins that are different
					// than the current spin, accounting for the free boundaries.
					num_diff=0;
					if (x>0 && *(spins+(x-1)+y*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
					if (x<xlen-1 && *(spins+(x+1)+y*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
					if (y>0 && *(spins+x+(y-1)*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
					if (y<ylen-1 && *(spins+x+(y+1)*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
					if (z>0 && *(spins+x+y*xlen+(z-1)*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
					if (z<zlen-1 && *(spins+x+y*xlen+(z+1)*area)!=*(spins+x+y*xlen+z*area)) num_diff++;

					// Check if the current spin is in the bulk.
					if (x>0 && x<xlen-1 && y>0 && y<ylen-1 && z>0 && z<zlen-1)
					{
						// Save the type of this spin (between 0 and 6).
						if (num_diff==0) *(state+x+y*xlen+z*area)=0;
						if (num_diff==1) *(state+x+y*xlen+z*area)=1;
						if (num_diff==2) *(state+x+y*xlen+z*area)=2;
						if (num_diff==3) *(state+x+y*xlen+z*area)=3;
						if (num_diff==4) *(state+x+y*xlen+z*area)=4;
						if (num_diff==5) *(state+x+y*xlen+z*area)=5;
						if (num_diff==6) *(state+x+y*xlen+z*area)=6;
					}

					// Check if the current spin is on a face.
					if (((x==0 || x==xlen-1) && y>0 && y<ylen-1 && z>0 && z<zlen-1) || ((y==0 || y==ylen-1) && z>0 && z<zlen-1 && x>0 && x<xlen-1) || ((z==0 || z==zlen-1) && x>0 && x<xlen-1 && y>0 && y<ylen-1))
					{
						// Save the type of this spin (between 7 and 12).
						if (num_diff==0) *(state+x+y*xlen+z*area)=7;
						if (num_diff==1) *(state+x+y*xlen+z*area)=8;
						if (num_diff==2) *(state+x+y*xlen+z*area)=9;
						if (num_diff==3) *(state+x+y*xlen+z*area)=10;
						if (num_diff==4) *(state+x+y*xlen+z*area)=11;
						if (num_diff==5) *(state+x+y*xlen+z*area)=12;
					}

					// Check if the current spin is on an edge.
					if (((x==0 || x==xlen-1) && (y==0 || y==ylen-1) && z>0 && z<zlen-1) || ((y==0 || y==ylen-1) && (z==0 || z==zlen-1) && x>0 && x<xlen-1) || ((z==0 || z==zlen-1) && (x==0 || x==xlen-1) && y>0 && y<ylen-1))
					{
						// Save the type of this spin (between 13 and 17).
						if (num_diff==0) *(state+x+y*xlen+z*area)=13;
						if (num_diff==1) *(state+x+y*xlen+z*area)=14;
						if (num_diff==2) *(state+x+y*xlen+z*area)=15;
						if (num_diff==3) *(state+x+y*xlen+z*area)=16;
						if (num_diff==4) *(state+x+y*xlen+z*area)=17;
					}

					// Check if the current spin is at a corner of the lattice.
					if ((x==0 || x==xlen-1) && (y==0 || y==ylen-1) && (z==0 || z==zlen-1))
					{
						// Save the type of this spin (between 18 and 21).
						if (num_diff==0) *(state+x+y*xlen+z*area)=18;
						if (num_diff==1) *(state+x+y*xlen+z*area)=19;
						if (num_diff==2) *(state+x+y*xlen+z*area)=20;
						if (num_diff==3) *(state+x+y*xlen+z*area)=21;
					}

					// Add this spin to the correct list.
					(*index[*(state+x+y*xlen+z*area)])++;
					*(index[*(state+x+y*xlen+z*area)]+*index[*(state+x+y*xlen+z*area)])=x+y*xlen+z*area;
					*(map[*(state+x+y*xlen+z*area)]+x+y*xlen+z*area)=*index[*(state+x+y*xlen+z*area)];
				}
			}
		}

		// Determine the energy and magnetization of the system.
		parameters->mag=0;
		parameters->energy=0;
		for (z=0; z<zlen; z++)
		{
			for (y=0; y<ylen; y++)
			{
				for (x=0; x<xlen; x++)
				{
					if (x<xlen-1 && *(spins+(x+1)+y*xlen+z*area)!=*(spins+x+y*xlen+z*area)) parameters->energy+=2;
					if (y<ylen-1 && *(spins+x+(y+1)*xlen+z*area)!=*(spins+x+y*xlen+z*area)) parameters->energy+=2;
					if (z<zlen-1 && *(spins+x+y*xlen+(z+1)*area)!=*(spins+x+y*xlen+z*area)) parameters->energy+=2;
					parameters->mag+=*(spins+x+y*xlen+z*area);
				}
			}
		}
	}

	parameters->steps=0;
	parameters->time=0;
	
	parameters->coordinate=0;
	parameters->move=0;

	// Send 'begin' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_begin, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	// If both 'maxsteps' and 'maxtime' are zero, then there is nothing to do.
	if (parameters->maxsteps==0 && parameters->maxtime==0) return 0;
	
	number_of_spin_types=0;
	for (i=0; i<22; i++)
	{
		active[i]=*index[i];
		if (*index[i]!=0)
		{
			number_of_spin_types++;
		}
	}

	// Set the probability arrays.
	// This is used for correctly computing the time increment on the first step.
	if (temp>0)
	{
		for (i=0; i<7; i++)
		{
			prob[i]=1/(double)(1+exp((4*(3-i))/temp));
		}
		prob[7]=1/(double)(1+exp(10/temp));
		prob[8]=1/(double)(1+exp(6/temp));
		prob[9]=1/(double)(1+exp(2/temp));
		prob[10]=1/(double)(1+exp(-2/temp));
		prob[11]=1/(double)(1+exp(-6/temp));
		prob[12]=1/(double)(1+exp(-10/temp));
		prob[13]=1/(double)(1+exp(8/temp));
		prob[14]=1/(double)(1+exp(4/temp));
		prob[15]=0.5;
		prob[16]=1/(double)(1+exp(-4/temp));
		prob[17]=1/(double)(1+exp(-8/temp));
		prob[18]=1/(double)(1+exp(6/temp));
		prob[19]=1/(double)(1+exp(2/temp));
		prob[20]=1/(double)(1+exp(-2/temp));
		prob[21]=1/(double)(1+exp(-6/temp));
	}
	else
	{
		for (i=0; i<3; i++)
		{
			prob[i]=0;
			prob[i+4]=1;
		}
		prob[3]=0.5;
		prob[7]=0;
		prob[8]=0;
		prob[9]=0;
		prob[10]=1;
		prob[11]=1;
		prob[12]=1;
		prob[13]=0;
		prob[14]=0;
		prob[15]=0.5;
		prob[16]=1;
		prob[17]=1;
		prob[18]=0;
		prob[19]=0;
		prob[20]=1;
		prob[21]=1;
	}

	do
	{
		// Increment the number of steps.
		(parameters->steps)++;

		// Update the time elapsed.  The time increment is drawn from an
		// exponential distribution.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);
		(parameters->time)+=(double)(-log(1-random_number)/(active[0]*prob[0]+active[1]*prob[1]+active[2]*prob[2]+active[3]*prob[3]+active[4]*prob[4]+active[5]*prob[5]+active[6]*prob[6]+active[7]*prob[7]+active[8]*prob[8]+active[9]*prob[9]+active[10]*prob[10]+active[11]*prob[11]+active[12]*prob[12]+active[13]*prob[13]+active[14]*prob[14]+active[15]*prob[15]+active[16]*prob[16]+active[17]*prob[17]+active[18]*prob[18]+active[19]*prob[19]+active[20]*prob[20]+active[21]*prob[21]));

		// Check if the probabilities of flipping spins of different types must be recomputed.
		if (update_prob==1)
		{
			if (temp>0)
			{
				for (i=0; i<7; i++)
				{
					prob[i]=1/(double)(1+exp((4*(3-i))/temp));
				}
				prob[7]=1/(double)(1+exp(10/temp));
				prob[8]=1/(double)(1+exp(6/temp));
				prob[9]=1/(double)(1+exp(2/temp));
				prob[10]=1/(double)(1+exp(-2/temp));
				prob[11]=1/(double)(1+exp(-6/temp));
				prob[12]=1/(double)(1+exp(-10/temp));
				prob[13]=1/(double)(1+exp(8/temp));
				prob[14]=1/(double)(1+exp(4/temp));
				prob[15]=0.5;
				prob[16]=1/(double)(1+exp(-4/temp));
				prob[17]=1/(double)(1+exp(-8/temp));
				prob[18]=1/(double)(1+exp(6/temp));
				prob[19]=1/(double)(1+exp(2/temp));
				prob[20]=1/(double)(1+exp(-2/temp));
				prob[21]=1/(double)(1+exp(-6/temp));
			}
			else
			{
				for (i=0; i<3; i++)
				{
					prob[i]=0;
					prob[i+4]=1;
				}
				prob[3]=0.5;
				prob[7]=0;
				prob[8]=0;
				prob[9]=0;
				prob[10]=1;
				prob[11]=1;
				prob[12]=1;
				prob[13]=0;
				prob[14]=0;
				prob[15]=0.5;
				prob[16]=1;
				prob[17]=1;
				prob[18]=0;
				prob[19]=0;
				prob[20]=1;
				prob[21]=1;
			}
			update_prob=0;
		}

		// Check if the sum of probabilities array must be updated.
		if (update_prob_num==1)
		{
			j=0;
			for (i=0; i<22; i++)
			{
				if (*index[i]!=0)
				{
					if (j==0) prob_num[j]=(*index[i])*prob[i];
					else prob_num[j]=prob_num[j-1]+(*index[i])*prob[i];
					
					prob_num_type[j]=i;
					j++;
				}
								
				// Check if all spin types in the system are included in the `prob_num' array.
				if (j==number_of_spin_types) break;
			}
			
			// Rescale the `prob_num' array so that any random number between 0 and 1 points
			// to a spin type.
			for (i=0; i<j-1; i++)
			{
				prob_num[i]=prob_num[i]/prob_num[j-1];
			}
			prob_num[j-1]=1;
			
			update_prob_num=0;
		}

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Determine the energy of the spin that is selected to flip.
		// Also determine the energy of the spin after it is flipped.
		for (j=0; j<number_of_spin_types; j++)
		{
			if (prob_num[j]>random_number) break;
		}
		type_start[0]=prob_num_type[j];

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Choose a spin to flip.	
		j=1+(int)((*index[type_start[0]])*random_number);
		position[0]=*(index[type_start[0]]+j);

		// Get the x, y, and z coordinates of the selected spin.
		z=(int)(position[0]/area);
		y=(int)((position[0]-z*area)/xlen);
		x=(int)(position[0]-z*area-y*xlen);

		// Flip the spin.
		*(spins+position[0])=-*(spins+position[0]);
		
		// Record the flip.
		parameters->coordinate=position[0];
		parameters->move=*(spins+position[0]);

		// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
		position_present[0]=1;
		position_present[1]=1;
		position_present[2]=1;
		position_present[3]=1;
		position_present[4]=1;
		position_present[5]=1;
		position_present[6]=1;
		if (x==0) position_present[1]=0;
		else position[1]=x-1+y*xlen+z*area;
		if (x==xlen-1) position_present[2]=0;
		else position[2]=x+1+y*xlen+z*area;
		if (y==0) position_present[3]=0;
		else position[3]=x+(y-1)*xlen+z*area;
		if (y==ylen-1) position_present[4]=0;
		else position[4]=x+(y+1)*xlen+z*area;
		if (z==0) position_present[5]=0;
		else position[5]=x+y*xlen+(z-1)*area;
		if (z==zlen-1) position_present[6]=0;
		else position[6]=x+y*xlen+(z+1)*area;

		// Save the starting and ending energies of the current spin and the neighboring spins.
		for (i=0; i<7; i++)
		{
			if (position_present[i]==1)
			{
				type_start[i]=*(state+position[i]);

				// Get the x, y, and z coordinates of the selected spin.
				z=(int)(position[i]/area);
				y=(int)((position[i]-z*area)/xlen);
				x=(int)(position[i]-z*area-y*xlen);

				// Count the number of neighboring spins that are different
				// than the current spin, accounting for the free boundaries.
				num_diff=0;
				if (x>0 && *(spins+(x-1)+y*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
				if (x<xlen-1 && *(spins+(x+1)+y*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
				if (y>0 && *(spins+x+(y-1)*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
				if (y<ylen-1 && *(spins+x+(y+1)*xlen+z*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
				if (z>0 && *(spins+x+y*xlen+(z-1)*area)!=*(spins+x+y*xlen+z*area)) num_diff++;
				if (z<zlen-1 && *(spins+x+y*xlen+(z+1)*area)!=*(spins+x+y*xlen+z*area)) num_diff++;

				// Check if the current spin is in the bulk.
				if (x>0 && x<xlen-1 && y>0 && y<ylen-1 && z>0 && z<zlen-1)
				{
					// Save the type of this spin (between 0 and 6).
					if (num_diff==0) type_end[i]=0;
					if (num_diff==1) type_end[i]=1;
					if (num_diff==2) type_end[i]=2;
					if (num_diff==3) type_end[i]=3;
					if (num_diff==4) type_end[i]=4;
					if (num_diff==5) type_end[i]=5;
					if (num_diff==6) type_end[i]=6;
				}

				// Check if the current spin is on a face.
				if (((x==0 || x==xlen-1) && y>0 && y<ylen-1 && z>0 && z<zlen-1) || ((y==0 || y==ylen-1) && z>0 && z<zlen-1 && x>0 && x<xlen-1) || ((z==0 || z==zlen-1) && x>0 && x<xlen-1 && y>0 && y<ylen-1))
				{
					// Save the type of this spin (between 7 and 12).
					if (num_diff==0) type_end[i]=7;
					if (num_diff==1) type_end[i]=8;
					if (num_diff==2) type_end[i]=9;
					if (num_diff==3) type_end[i]=10;
					if (num_diff==4) type_end[i]=11;
					if (num_diff==5) type_end[i]=12;
				}

				// Check if the current spin is on an edge.
				if (((x==0 || x==xlen-1) && (y==0 || y==ylen-1) && z>0 && z<zlen-1) || ((y==0 || y==ylen-1) && (z==0 || z==zlen-1) && x>0 && x<xlen-1) || ((z==0 || z==zlen-1) && (x==0 || x==xlen-1) && y>0 && y<ylen-1))
				{
					// Save the type of this spin (between 13 and 17).
					if (num_diff==0) type_end[i]=13;
					if (num_diff==1) type_end[i]=14;
					if (num_diff==2) type_end[i]=15;
					if (num_diff==3) type_end[i]=16;
					if (num_diff==4) type_end[i]=17;
				}

				// Check if the current spin is at a corner of the lattice.
				if ((x==0 || x==xlen-1) && (y==0 || y==ylen-1) && (z==0 || z==zlen-1))
				{
					// Save the type of this spin (between 18 and 21).
					if (num_diff==0) type_end[i]=18;
					if (num_diff==1) type_end[i]=19;
					if (num_diff==2) type_end[i]=20;
					if (num_diff==3) type_end[i]=21;
				}
			}
		}

		// Update the map and index arrays for the selected spin and its six neighboring spins.
		for (i=0; i<7; i++)
		{
			if (position_present[i]==1)
			{
				*(index[type_start[i]]+*(map[type_start[i]]+position[i]))=0;
				holes[type_start[i]][holes_count[type_start[i]]++]=*(map[type_start[i]]+position[i]);
				*(map[type_start[i]]+position[i])=0;

				(*index[type_end[i]])++;
				*(index[type_end[i]]+*index[type_end[i]])=position[i];
				*(map[type_end[i]]+position[i])=*index[type_end[i]];

				*(state+position[i])=type_end[i];
			}
		}

		// Fill in holes in the active spins arrays.		
		for (i=0; i<22; i++)
		{
			holes_count[i]--;
			while (holes_count[i]>=0)
			{
				if (*(index[i]+*index[i])!=0 || (*(index[i]+*index[i])==0 && *map[i]==*index[i]))
				{
					*(index[i]+holes[i][holes_count[i]])=*(index[i]+*index[i]);
					*(map[i]+*(index[i]+*index[i]))=holes[i][holes_count[i]];
					*(index[i]+*index[i])=0;
					holes[i][holes_count[i]]=0;
				}
				else
				{
					for (a=0; a<6; a++)
					{
						if (holes[i][a]==*index[i])
						{
							for (b=a; b<6; b++)
							{
								holes[i][b]=holes[i][b+1];
							}
							break;
						}
					}
				}
				
				(*index[i])--;
				holes_count[i]--;

				if (*index[i]==0) break;
			}
			holes_count[i]=0;
		}

		// Check if the sum of probabilities array needs updating.
		for (i=0; i<22; i++)
		{
			if (active[i]!=*index[i])
			{
				update_prob_num=1;
				
				if (active[i]!=0 && *index[i]==0) number_of_spin_types--;
				if (active[i]==0 && *index[i]!=0) number_of_spin_types++;
			}
		}
		
		for (i=0; i<22; i++)
		{
			active[i]=*index[i];
		}

		// Update the energy and magnetization.
		if (type_start[0]<7) parameters->energy+=4*(3-type_start[0]);
		else
		{
			if (type_start[0]==7) parameters->energy+=10;
			if (type_start[0]==8) parameters->energy+=6;
			if (type_start[0]==9) parameters->energy+=2;
			if (type_start[0]==10) parameters->energy+=-2;
			if (type_start[0]==11) parameters->energy+=-6;
			if (type_start[0]==12) parameters->energy+=-10;
			if (type_start[0]==13) parameters->energy+=8;
			if (type_start[0]==14) parameters->energy+=4;
			//if (type_start[0]==15) parameters->energy+=0;
			if (type_start[0]==16) parameters->energy+=-4;
			if (type_start[0]==17) parameters->energy+=-8;
			if (type_start[0]==18) parameters->energy+=6;
			if (type_start[0]==19) parameters->energy+=2;
			if (type_start[0]==20) parameters->energy+=-2;
			if (type_start[0]==21) parameters->energy+=-6;
		}
		parameters->mag+=2*(*(spins+position[0]));
		
		// Do intermediate processing.
		if (step!=0)
		{
			while (step[step_index]!=0 && step_index<step_size)
			{
				result=step[step_index++](command_run, 0, data, data_parameters, data_size, parameters);
				if (result==result_error) return result_error;
				else if (result==result_done) {evolve_continue=0; break;}
			}
			step_index=0;
		}
		
		// If either `temp' or `bias' was changed by an external function,
		// then the probabilities need updating.
		if (parameters->temp!=temp || parameters->bias!=bias)
		{
			update_prob=1;
			update_prob_num=1;
		}
	}
	while (evolve_continue==1 &&
		(temp>0 || *index[3]>0 || *index[4]>0 || *index[5]>0 || *index[6]>0 || *index[10]>0 || *index[11]>0 || *index[12]>0 || *index[15]>0 || *index[16]>0 || *index[17]>0 || *index[20]>0 || *index[21]>0) &&
		((parameters->steps>0 && parameters->steps<parameters->maxsteps) ||
		(parameters->time>0 && parameters->time<parameters->maxtime)));

	// Send 'end' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_end, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	return 0;
}

short int run7_2d (short int (*step[])(), short int step_size, void *data[], void *data_parameters[], short int data_size, struct run_parameters *parameters, short int set_arrays)
{
	// Load all parameter values.
	struct rng_struct *rng_struct=parameters->rng_struct;
	int xlen=parameters->xlen;
	int ylen=parameters->ylen;
	int zlen=parameters->zlen;
	short int *spins_initial=parameters->spins_initial;
	short int *spins=parameters->spins;
	short int *state_initial=parameters->state_initial;
	short int *state=parameters->state;
	int *map[4];
	int *index[4];
	double temp=parameters->temp;
	double bias=parameters->bias;

	short int result, step_index=0, evolve_continue=1;

	// A random number between 0 inclusive and 1 exclusive is stored here.
	double random_number;
	
	int a, b, i, j;

	int x, y, z;

	int xplus;
	int yplus;
	int zplus;

	int area=xlen*ylen;
	int size=area*zlen;

	// If the values of `temp' and/or `bias' are changed by an external function, then the
	// probabilities of selecting spins of different types must be recomputed.
	//
	// These are set to `1' if the probabilities of selecting spins of different
	// energies need updating.
	//
	// If only `update_prob_num' is set to `1', then the probabilities are the same,
	// but the sum of probabilities array must be updated.
	//
	short int update_prob=1;
	short int update_prob_num=1;
	
	for (i=0; i<4; i++)
	{
		map[i]=parameters->map[i];
		index[i]=parameters->index[i];
	}

	// The probabilities of flipping spins with different energies are stored here.
	double prob[4];
	double prob_num[4];
	int prob_num_type[4];
	
	// The number of spins of different types is stored here.
	int number_of_spin_types;

	// The positions of the three spins neighboring the selected spin are stored here.
	int position[4];

	// The energies of the selected spins before and after the flip are stored here.
	int type_start[4];
	int type_end[4];

	// The numbers of spins with different energies before the previous step are saved here.
	// These numbers are used to determine if the number of spin types increases or decreases.
	int active[4];
	
	int holes[4][4]={};
	int holes_count[4]={};

	if (set_arrays==1)
	{
		memcpy (spins, spins_initial, sizeof(short int)*xlen*ylen*zlen);
		memcpy (state, state_initial, sizeof(short int)*xlen*ylen*zlen);

		for (i=0; i<4; i++)
		{
			*(index[i])=0;
		}

		for (j=0; j<xlen*ylen*zlen; j++)
		{
			for (i=0; i<4; i++)
			{
				*(index[i]+1+j)=0;
				*(map[i]+j)=0;
			}
		}

		// Determine the type of each spin.
		for (z=0; z<zlen; z++)
		{
			for (y=0; y<ylen; y++)
			{
				for (x=0; x<xlen; x++)
				{
					// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
					if (x==xlen-1) xplus=0;
					else xplus=x+1;
					if (y==ylen-1) yplus=0;
					else yplus=y+1;
					if (z==zlen-1) zplus=0;
					else zplus=z+1;

					// Save the type of this spin (between 0 and 3).
					*(state+x+y*xlen+z*area)=
						(3-(*(spins+x+y*xlen+z*area)*
						(*(spins+xplus+y*xlen+z*area)+
						 *(spins+x+yplus*xlen+z*area)+
						 *(spins+x+y*xlen+zplus*area))))/2;

					// Add this spin to the correct list.
					(*index[*(state+x+y*xlen+z*area)])++;
					*(index[*(state+x+y*xlen+z*area)]+*index[*(state+x+y*xlen+z*area)])=x+y*xlen+z*area;
					*(map[*(state+x+y*xlen+z*area)]+x+y*xlen+z*area)=*index[*(state+x+y*xlen+z*area)];
				}
			}
		}

		// Determine the energy and magnetization of the system.
		parameters->mag=0;
		parameters->energy=0;
		for (i=0; i<size; i++)
		{
			z=(int)(i/area);
			y=(int)((i-z*area)/xlen);
			x=(int)(i-z*area-y*xlen);

			if (x==xlen-1) position[0]=y*xlen+z*area;
			else position[0]=x+1+y*xlen+z*area;
			if (y==ylen-1) position[1]=x+z*area;
			else position[1]=x+(y+1)*xlen+z*area;
			if (z==zlen-1) position[2]=x+y*xlen;
			else position[2]=x+y*xlen+(z+1)*area;

			parameters->energy+=bias*(*(spins+i));
			for (j=0; j<3; j++)
			{
				parameters->energy-=*(spins+i)*(*(spins+position[j]));
			}
			
			parameters->mag+=*(spins+i);
		}
		// This ensures that, with no bias field, the energy is between 0 (ground state) and
		// 6*(number of spins) (antiferromagnetic state).
		parameters->energy+=3*size;
	}

	parameters->steps=0;
	parameters->time=0;
	
	parameters->coordinate=0;
	parameters->move=0;

	// Send 'begin' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_begin, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	// If both 'maxsteps' and 'maxtime' are zero, then there is nothing to do.
	if (parameters->maxsteps==0 && parameters->maxtime==0) return 0;
	
	number_of_spin_types=0;
	for (i=0; i<4; i++)
	{
		active[i]=*index[i];
		if (*index[i]!=0)
		{
			number_of_spin_types++;
		}
	}

	// Set the probability arrays.
	// This is used for correctly computing the time increment on the first step.
	if (temp>0)
	{
		for (i=0; i<4; i++)
		{
			prob[i]=1/(double)(1+exp((4*(1.5-i))/temp));
		}
	}
	else
	{
		prob[0]=0;
		prob[1]=0;
		prob[2]=1;
		prob[3]=1;
	}

	do
	{
		// Increment the number of steps.
		(parameters->steps)++;

		// Update the time elapsed.  The time increment is drawn from an
		// exponential distribution.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);
		(parameters->time)+=(double)(-log(1-random_number)/(active[0]*prob[0]+active[1]*prob[1]+active[2]*prob[2]+active[3]*prob[3]));

		// Check if the probabilities of flipping spins of different types must be recomputed.
		if (update_prob==1)
		{
			if (temp>0)
			{
				for (i=0; i<4; i++)
				{
					prob[i]=1/(double)(1+exp((4*(1.5-i))/temp));
				}
			}
			else
			{
				prob[0]=0;
				prob[1]=0;
				prob[2]=1;
				prob[3]=1;
			}
			update_prob=0;
		}

		// Check if the sum of probabilities array must be updated.
		if (update_prob_num==1)
		{
			j=0;
			for (i=0; i<4; i++)
			{
				if (*index[i]!=0)
				{
					if (j==0) prob_num[j]=(*index[i])*prob[i];
					else prob_num[j]=prob_num[j-1]+(*index[i])*prob[i];
					
					prob_num_type[j]=i;
					j++;
				}
								
				// Check if all spin types in the system are included in the `prob_num' array.
				if (j==number_of_spin_types) break;
			}
			
			// Rescale the `prob_num' array so that any random number between 0 and 1 points
			// to a spin type.
			for (i=0; i<j-1; i++)
			{
				prob_num[i]=prob_num[i]/prob_num[j-1];
			}
			prob_num[j-1]=1;
			
			update_prob_num=0;
		}

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Determine the energy of the spin that is selected to flip.
		// Also determine the energy of the spin after it is flipped.
		for (j=0; j<number_of_spin_types; j++)
		{
			if (prob_num[j]>random_number) break;
		}

		type_start[0]=prob_num_type[j];
		type_end[0]=3-type_start[0];

		// Generate a random number.
		rng_struct->rng_next(rng_struct);
		random_number=(rng_struct->current_double);

		// Choose a spin to flip.	
		j=1+(int)((*index[type_start[0]])*random_number);
		position[0]=*(index[type_start[0]]+j);

		// Get the x, y, and z coordinates of the selected spin.
		z=(int)(position[0]/area);
		y=(int)((position[0]-z*area)/xlen);
		x=(int)(position[0]-z*area-y*xlen);

		// Flip the spin.
		*(spins+position[0])=-*(spins+position[0]);
		
		// Record the flip.
		parameters->coordinate=position[0];
		parameters->move=*(spins+position[0]);

		// Determine the coordinates of the neighboring spins, accounting for the boundary conditions.
		if (x==xlen-1) position[1]=y*xlen+z*area;
		else position[1]=x+1+y*xlen+z*area;
		if (y==ylen-1) position[2]=x+z*area;
		else position[2]=x+(y+1)*xlen+z*area;
		if (z==zlen-1) position[3]=x+y*xlen;
		else position[3]=x+y*xlen+(z+1)*area;

		// Save the starting and ending energies of the three neighboring spins.
		for (i=1; i<4; i++)
		{
			type_start[i]=*(state+position[i]);
			type_end[i]=type_start[i]-*(spins+position[i])*(*(spins+position[0]));
		}

		// Update the map and index arrays for the selected spin and its six neighboring spins.
		for (i=0; i<4; i++)
		{
			*(index[type_start[i]]+*(map[type_start[i]]+position[i]))=0;
			holes[type_start[i]][holes_count[type_start[i]]++]=*(map[type_start[i]]+position[i]);
			*(map[type_start[i]]+position[i])=0;

			(*index[type_end[i]])++;
			*(index[type_end[i]]+*index[type_end[i]])=position[i];
			*(map[type_end[i]]+position[i])=*index[type_end[i]];

			*(state+position[i])=type_end[i];
		}

		// Fill in holes in the active spins arrays.		
		for (i=0; i<4; i++)
		{
			holes_count[i]--;
			while (holes_count[i]>=0)
			{
				if (*(index[i]+*index[i])!=0 || (*(index[i]+*index[i])==0 && *map[i]==*index[i]))
				{
					*(index[i]+holes[i][holes_count[i]])=*(index[i]+*index[i]);
					*(map[i]+*(index[i]+*index[i]))=holes[i][holes_count[i]];
					*(index[i]+*index[i])=0;
					holes[i][holes_count[i]]=0;
				}
				else
				{
					for (a=0; a<3; a++)
					{
						if (holes[i][a]==*index[i])
						{
							for (b=a; b<3; b++)
							{
								holes[i][b]=holes[i][b+1];
							}
							break;
						}
					}
				}
				
				(*index[i])--;
				holes_count[i]--;

				if (*index[i]==0) break;
			}
			holes_count[i]=0;
		}

		// Check if the sum of probabilities array needs updating.
		for (i=0; i<4; i++)
		{
			if (active[i]!=*index[i])
			{
				update_prob_num=1;
				
				if (active[i]!=0 && *index[i]==0) number_of_spin_types--;
				if (active[i]==0 && *index[i]!=0) number_of_spin_types++;
			}
		}
		
		for (i=0; i<4; i++)
		{
			active[i]=*index[i];
		}

		// Update the energy and magnetization.
		parameters->energy+=4*(1.5-type_start[0]);
		parameters->mag+=2*(*(spins+position[0]));
		
		// Do intermediate processing.
		if (step!=0)
		{
			while (step[step_index]!=0 && step_index<step_size)
			{
				result=step[step_index++](command_run, 0, data, data_parameters, data_size, parameters);
				if (result==result_error) return result_error;
				else if (result==result_done) {evolve_continue=0; break;}
			}
			step_index=0;
		}
		
		// If either `temp' or `bias' was changed by an external function,
		// then the probabilities need updating.
		if (parameters->temp!=temp || parameters->bias!=bias)
		{
			update_prob=1;
			update_prob_num=1;
		}
	}
	while (evolve_continue==1 &&
		(temp>0 || *index[2]>0 || *index[3]>0) &&
		((parameters->steps>0 && parameters->steps<parameters->maxsteps) ||
		(parameters->time>0 && parameters->time<parameters->maxtime)));

	// Send 'end' to all functions in 'step'.
	if (step!=0)
	{
		while (step[step_index]!=0 && step_index<step_size)
		{
			if (step[step_index++](command_end, 0, data, data_parameters, data_size, parameters)==result_error) return result_error;
		}
		step_index=0;
	}

	return 0;
}

