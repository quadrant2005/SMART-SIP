use configdata;
sub expand { my ($o)=@_; my $s=$unified_info{sources}->{$o}; return ($o) unless $s && @$s; my @r; for my $x (@$s) { push @r, expand($x) } @r }
my %d;
for my $lib (qw(libcrypto libssl)) {
  my @tops = @{$unified_info{sources}->{$lib}};
  push @tops, @{$unified_info{sources}->{"providers/libdefault.a"}||[]}, @{$unified_info{sources}->{"providers/libcommon.a"}||[]} if $lib eq 'libcrypto';
  for my $o (@tops) { for my $s (expand($o)) { next if $d{$s}++; print "$lib $s\n" } }
}
