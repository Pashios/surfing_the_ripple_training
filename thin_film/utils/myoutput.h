/**
# Purpose
Small header file that outputs the *unstructured* ```scalar``` fields in binary
form on adapted meshes.
*/
@if !_MPI
trace
void output_data (
    scalar *f_list,
    char   *dir,
    double	t={-1.0},
    char	 *suffix=NULL)
{
/**
outputs are written in a separate directory (```dir```) to avoid pollution
*/
	for (scalar f in f_list)
	{
		char filename[60];

    if (suffix) sprintf(filename, "%sdata_%s_%s.bin", dir, f.name, suffix);
    else sprintf(filename, "%sdata_%s_%06.02f.bin", dir, f.name, t);

    FILE * fh = fopen(filename,"w");

		boundary({f});

		foreach()
		{
			const double lvl = (double) level;
			fwrite(&lvl,sizeof(double),1,fh);
			fwrite(&x  ,sizeof(double),1,fh);
			fwrite(&y  ,sizeof(double),1,fh);
#if dimension==3
			fwrite(&z,sizeof(double),1,fh);
#endif
			fwrite(&Delta,sizeof(double),1,fh);
			fwrite(&f[]  ,sizeof(double),1,fh);
		}
		fclose(fh);
	}
}
@else // _MPI
trace
void output_data (
    scalar *f_list,
    char   *dir,
    double	t={-1.0},
    char	 *suffix=NULL)
{
	for (scalar f in f_list)
	{
		char filename[60];
    if (suffix) sprintf(filename, "%sdata_%s_%s.bin", dir, f.name, suffix);
    else sprintf(filename, "%sdata_%s_%06.02f.bin", dir, f.name, t);

		FILE * fh = fopen(filename,"w");

		boundary({f});

		scalar index = {-1};
		index = new scalar;
		z_indexing (index,true);

#if dimension==2
		const int len = 5*sizeof(double);
#elif dimension==3
		const int len = 6*sizeof(double);
#endif

		foreach()
		{
		  if (is_local(cell))
			{
		  	const int offset = index[]*len;
		  	fseek(fh,offset,SEEK_SET);
		  	const double lvl = (double) level;

		  	fwrite(&lvl,sizeof(double),1,fh);
		  	fwrite(&x,sizeof(double),1,fh);
		  	fwrite(&y,sizeof(double),1,fh);
#if dimension==3
				fwrite(&z,sizeof(double),1,fh);
#endif
	  		fwrite(&Delta,sizeof(double),1,fh);
	  		fwrite(&f[],sizeof(double),1,fh);
			}
		}

		delete({index});
		fclose(fh);
	}
}
@endif // _MPI
